#include "SceneCollisionSystem.h"
#include "SceneGraph/Scene.h"
#include "ScenePhysics.h"
#include "ColliderComponent.h"
#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

namespace KujataEngine {

namespace {

enum class CollisionEventPhase {
	Enter,
	Stay,
	Exit,
};

std::string MakeCollisionPairKey(const ColliderComponent& colliderA, const ColliderComponent& colliderB) {
	uint64_t idA = colliderA.GetRuntimeId();
	uint64_t idB = colliderB.GetRuntimeId();
	if (idA > idB) {
		std::swap(idA, idB);
	}

	return std::to_string(idA) + ":" + std::to_string(idB);
}

/// <summary>
/// ownerの通知を受けるコンポーネントへ衝突を知らせ、flipNormalがtrueなら法線を反転して自分から相手への向きにする。
/// </summary>
void NotifyCollisionToComponents(GameObject* owner, ColliderComponent* self, ColliderComponent* other, bool isTrigger, CollisionEventPhase phase, const Contact* contact, bool flipNormal) {
	if (!owner || !self || !other) {
		return;
	}

	GameObject* otherOwner = other->GetOwner();

	// 通知の中でComponentが足されて一覧が伸びても壊れないように、始めた時点の数だけを番号で回す。
	const std::vector<std::unique_ptr<Component>>& components = owner->GetComponents();
	const size_t componentCount = components.size();
	for (size_t i = 0; i < componentCount; i++) {
		Component* component = components[i].get();
		if (!component || !component->IsEnabled()) {
			continue;
		}

		// 通知を受け取ると宣言したコンポーネントにだけ知らせる。
		ICollisionListener* listener = dynamic_cast<ICollisionListener*>(component);
		if (!listener) {
			continue;
		}

		if (isTrigger) {
			if (phase == CollisionEventPhase::Enter) {
				listener->OnTriggerEnter(otherOwner);
			} else if (phase == CollisionEventPhase::Stay) {
				listener->OnTriggerStay(otherOwner);
			} else if (phase == CollisionEventPhase::Exit) {
				listener->OnTriggerExit(otherOwner);
			}
			continue;
		}

		Collision collision{};
		collision.self = owner;
		collision.other = otherOwner;
		// 接触情報は、非トリガーで交差しているときだけある。
		if (contact) {
			collision.normal = flipNormal ? contact->normal * -1.0f : contact->normal;
			collision.penetrationDepth = contact->depth;
			collision.point = contact->point;
		} else {
			collision.point = self->GetWorldCenter();
		}

		if (phase == CollisionEventPhase::Enter) {
			listener->OnCollisionEnter(collision);
		} else if (phase == CollisionEventPhase::Stay) {
			listener->OnCollisionStay(collision);
		} else if (phase == CollisionEventPhase::Exit) {
			listener->OnCollisionExit(collision);
		}
	}
}

void NotifyCollisionPair(ColliderComponent* colliderA, ColliderComponent* colliderB, bool isTrigger, CollisionEventPhase phase, const Contact* contact = nullptr) {
	if (!colliderA || !colliderB) {
		return;
	}

	// contact は colliderA→colliderB 基準。B側へは normal を反転して渡す。
	NotifyCollisionToComponents(colliderA->GetOwner(), colliderA, colliderB, isTrigger, phase, contact, false);
	NotifyCollisionToComponents(colliderB->GetOwner(), colliderB, colliderA, isTrigger, phase, contact, true);
}

void CollectSceneColliders(Scene& scene, std::vector<ColliderComponent*>& outColliders) {
	outColliders.clear();

	for (const std::unique_ptr<GameObject>& gameObject : scene.GetGameObjects()) {
		// 削除の印が付いた物は、消えるまでの間も当たらず動かない。
		if (!gameObject || !gameObject->IsActive() || gameObject->IsDestroyed()) {
			continue;
		}

		for (const std::unique_ptr<Component>& component : gameObject->GetComponents()) {
			if (!component || !component->IsEnabled()) {
				continue;
			}

			ColliderComponent* collider = dynamic_cast<ColliderComponent*>(component.get());
			if (!collider) {
				continue;
			}

			outColliders.push_back(collider);
		}
	}
}

} // namespace

void SceneCollisionSystem::Update(Scene& scene) {
	std::vector<ColliderComponent*> colliders;
	CollectSceneColliders(scene, colliders);

	// ブロードフェーズとしてXの範囲が重ならない組を先に外し、総当たりより調べるペアを減らす。
	struct BroadPhaseEntry {
		size_t originalIndex;
		AABB aabb;
	};
	std::vector<BroadPhaseEntry> entries;
	entries.reserve(colliders.size());
	for (size_t index = 0; index < colliders.size(); ++index) {
		entries.push_back({index, colliders[index]->GetWorldAABB()});
	}
	// 本当に交差する組はXの範囲も必ず重なるので、Xの最小値で並べて調べても取りこぼさない。
	std::stable_sort(entries.begin(), entries.end(), [](const BroadPhaseEntry& lhs, const BroadPhaseEntry& rhs) { return lhs.aabb.min.x < rhs.aabb.min.x; });

	std::map<std::string, PairState> currentPairStates;

	std::vector<BroadPhaseEntry> active;
	for (const BroadPhaseEntry& entry : entries) {
		// activeのうち、今回のentryより手前でXレンジが終わっている(=もう重なりようがない)ものを外す。
		active.erase(std::remove_if(active.begin(), active.end(),
		                 [&entry](const BroadPhaseEntry& candidate) { return candidate.aabb.max.x < entry.aabb.min.x; }),
		    active.end());

		for (const BroadPhaseEntry& other : active) {
			// ソートした順ではなく元の並びで番号が小さい方をAにして、接触法線の向きを毎回同じにする。
			size_t indexA = (std::min)(entry.originalIndex, other.originalIndex);
			size_t indexB = (std::max)(entry.originalIndex, other.originalIndex);
			ColliderComponent* colliderA = colliders[indexA];
			ColliderComponent* colliderB = colliders[indexB];

			GameObject* ownerA = colliderA->GetOwner();
			GameObject* ownerB = colliderB->GetOwner();
			if (ownerA == ownerB) {
				continue;
			}
			if (!colliderA->Intersects(*colliderB)) {
				continue;
			}

			bool isTrigger = colliderA->IsTrigger() || colliderB->IsTrigger();

			// 非トリガーだけ接触情報を求めて押し出しと反射を行い、同じ情報をイベントにも渡す。
			Contact contact{};
			bool hasContact = false;
			if (!isTrigger) {
				hasContact = colliderA->ComputeContact(*colliderB, contact);
				if (hasContact) {
					ScenePhysics::ResolveCollisionResponse(colliderA, colliderB, contact);
				}
			}
			const Contact* contactPtr = hasContact ? &contact : nullptr;

			std::string pairKey = MakeCollisionPairKey(*colliderA, *colliderB);
			currentPairStates[pairKey] = {colliderA, colliderB, isTrigger};

			auto previous = pairStates_.find(pairKey);
			if (previous == pairStates_.end()) {
				NotifyCollisionPair(colliderA, colliderB, isTrigger, CollisionEventPhase::Enter, contactPtr);
				continue;
			}

			if (previous->second.isTrigger != isTrigger) {
				NotifyCollisionPair(previous->second.colliderA, previous->second.colliderB, previous->second.isTrigger, CollisionEventPhase::Exit);
				NotifyCollisionPair(colliderA, colliderB, isTrigger, CollisionEventPhase::Enter, contactPtr);
				continue;
			}

			NotifyCollisionPair(colliderA, colliderB, isTrigger, CollisionEventPhase::Stay, contactPtr);
		}

		active.push_back(entry);
	}

	for (const auto& [pairKey, previousState] : pairStates_) {
		if (currentPairStates.contains(pairKey)) {
			continue;
		}

		// 無効にされた相手とのペアもここに来るので、EnterとExitの数がそろう。
		NotifyCollisionPair(previousState.colliderA, previousState.colliderB, previousState.isTrigger, CollisionEventPhase::Exit);
	}

	pairStates_ = std::move(currentPairStates);
}

void SceneCollisionSystem::ForgetGameObject(GameObject* gameObject) {
	// 通知の途中で記憶が変わらないように、先に忘れる組を集める。
	std::vector<std::string> forgottenKeys;
	for (const std::pair<const std::string, PairState>& entry : pairStates_) {
		const PairState& pair = entry.second;
		if (pair.colliderA->GetOwner() == gameObject || pair.colliderB->GetOwner() == gameObject) {
			forgottenKeys.push_back(entry.first);
		}
	}

	for (const std::string& key : forgottenKeys) {
		const PairState pair = pairStates_[key];
		pairStates_.erase(key);
		NotifyCollisionPair(pair.colliderA, pair.colliderB, pair.isTrigger, CollisionEventPhase::Exit);
	}
}

} // namespace KujataEngine
