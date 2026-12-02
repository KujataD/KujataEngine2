#include "Physics.h"

#include "ColliderComponent.h"
#include "Core/Assert.h"
#include "Core/Geometry/Intersection.h"
#include "ScenePhysics.h"

#include <algorithm>

namespace KujataEngine {

// 1回の物理の更新で進める時間で、単位は秒。
static const float kFixedDeltaTime = 1.0f / 60.0f;

// 処理が詰まった後に追いつこうとして、さらに遅くなるのを防ぐ上限で、単位は秒。
static const float kMaxAccumulatedTime = kFixedDeltaTime * 5.0f;

/// <summary>
/// 線分がコライダーの形に当たる位置を、線分の始点を0、終点を1とした割合で求める。
/// </summary>
static bool RaycastCollider(const Segment& segment, const ColliderComponent* collider, float* ratio) {
	if (collider->GetShapeType() == ColliderShapeType::Box) {
		const BoxColliderComponent* box = static_cast<const BoxColliderComponent*>(collider);
		if (box->UsesWorldOBB()) {
			return RaycastSegment(segment, box->GetWorldOBB(), *ratio);
		}
		return RaycastSegment(segment, box->GetWorldAABB(), *ratio);
	}
	if (collider->GetShapeType() == ColliderShapeType::Capsule) {
		return RaycastSegment(segment, static_cast<const CapsuleColliderComponent*>(collider)->GetWorldCapsule(), *ratio);
	}
	return RaycastSegment(segment, collider->GetWorldSphere(), *ratio);
}

std::vector<std::string> Physics::GetProvidedServices() {
	return { kPhysicsQueryServiceName };
}

std::vector<std::string> Physics::GetRequiredServices() {
	return { kSceneServiceName, kTimeServiceName };
}

void Physics::Startup(ServiceRegistry& services, FrameLoop& frameLoop) {
	scene_ = static_cast<Scene*>(services.Get(kSceneServiceName));
	KUJATA_ASSERT(scene_ != nullptr);

	time_ = static_cast<ITime*>(services.Get(kTimeServiceName));
	KUJATA_ASSERT(time_ != nullptr);

	// 受け取る側がIPhysicsQuery*に戻せるように、void*にする前にIPhysicsQuery*へ変換する。
	services.Register(kPhysicsQueryServiceName, static_cast<IPhysicsQuery*>(this));

	// 消える物と触れていた相手にExitを送り、消えた物を指したままにしない。
	scene_->AddDestroyListener([this](GameObject* gameObject) {
		collisionSystem_.ForgetGameObject(gameObject);
	});

	frameLoop.Register(kUpdate, [this]() {
		Advance();
	});
}

bool Physics::Raycast(const Vector3& origin, const Vector3& direction, float maxDistance, uint32_t layerMask, RaycastHit* hit) {
	Segment segment;
	segment.origin = origin;
	segment.diff = direction * maxDistance;

	// 一番手前で当たった位置を、線分の上の割合で覚える。
	float nearestRatio = 1.0f;
	bool hasHit = false;
	for (const std::unique_ptr<GameObject>& gameObject : scene_->GetGameObjects()) {
		if (!gameObject->IsActive() || gameObject->IsDestroyed()) {
			continue;
		}

		for (const std::unique_ptr<Component>& component : gameObject->GetComponents()) {
			if (!component->IsEnabled()) {
				continue;
			}

			// 重なりを知るだけのトリガーは、線を止めない。
			const ColliderComponent* collider = dynamic_cast<const ColliderComponent*>(component.get());
			if (collider == nullptr || collider->IsTrigger() || (collider->GetLayerMaskBit() & layerMask) == 0) {
				continue;
			}

			float ratio = 0.0f;
			if (RaycastCollider(segment, collider, &ratio) && ratio <= nearestRatio) {
				nearestRatio = ratio;
				hasHit = true;
			}
		}
	}

	if (hasHit && hit != nullptr) {
		hit->distance = maxDistance * nearestRatio;
		hit->point = origin + segment.diff * nearestRatio;
	}
	return hasHit;
}

void Physics::Advance() {
	// 時間の速さを掛けた秒数を貯めるので、ゆっくりや停止も物理に効く。
	accumulatedTime_ = (std::min)(accumulatedTime_ + time_->GetDeltaTime(), kMaxAccumulatedTime);
	while (accumulatedTime_ >= kFixedDeltaTime) {
		Step();
		accumulatedTime_ -= kFixedDeltaTime;
	}
}

void Physics::Step() {
	ScenePhysics::IntegrateRigidbodies(*scene_, kFixedDeltaTime);

	// 動かした後の位置で衝突を調べ、押し出した結果を描画に反映する。
	scene_->UpdateWorldTransforms();
	collisionSystem_.Update(*scene_);
	scene_->UpdateWorldTransforms();
}

} // namespace KujataEngine
