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
		isRaycastTargetsDirty_ = true;
	});

	frameLoop.Register(kUpdate, [this]() {
		Advance();

		// 更新と物理で動いた後の位置と、物の数を変えずに後から付けた当たり判定を、フレームごとに拾う。
		isRaycastTargetsDirty_ = true;
	});
}

bool Physics::Raycast(const Vector3& origin, const Vector3& direction, float maxDistance, uint32_t layerMask, RaycastHit* hit) {
	Segment segment;
	segment.origin = origin;
	segment.diff = direction * maxDistance;

	RefreshRaycastTargets();

	// 一番手前で当たった位置を、線分の上の割合で覚える。
	float nearestRatio = 1.0f;
	bool hasHit = false;
	for (const RaycastTarget& target : raycastTargets_) {
		// 重なりを知るだけのトリガーは、線を止めない。
		const ColliderComponent* collider = target.collider;
		if (collider->IsTrigger() || (collider->GetLayerMaskBit() & layerMask) == 0 || !collider->IsEnabled()) {
			continue;
		}
		const GameObject* owner = collider->GetOwner();
		if (!owner->IsActive() || owner->IsDestroyed()) {
			continue;
		}

		float ratio = 0.0f;
		if (RaycastTargetShape(segment, target, &ratio) && ratio <= nearestRatio) {
			nearestRatio = ratio;
			hasHit = true;
		}
	}

	if (hasHit && hit != nullptr) {
		hit->distance = maxDistance * nearestRatio;
		hit->point = origin + segment.diff * nearestRatio;
	}
	return hasHit;
}

void Physics::RefreshRaycastTargets() {
	const std::vector<std::unique_ptr<GameObject>>& gameObjects = scene_->GetGameObjects();
	if (!isRaycastTargetsDirty_ && gameObjects.size() == raycastObjectCount_) {
		return;
	}
	isRaycastTargetsDirty_ = false;
	raycastObjectCount_ = gameObjects.size();

	// 型の判定とワールドでの形の計算は重いので、線ごとではなく集め直すときだけ行う。
	raycastTargets_.clear();
	for (const std::unique_ptr<GameObject>& gameObject : gameObjects) {
		for (const std::unique_ptr<Component>& component : gameObject->GetComponents()) {
			const ColliderComponent* collider = dynamic_cast<const ColliderComponent*>(component.get());
			if (collider == nullptr) {
				continue;
			}

			RaycastTarget target;
			target.collider = collider;
			if (collider->GetShapeType() == ColliderShapeType::Box) {
				const BoxColliderComponent* box = static_cast<const BoxColliderComponent*>(collider);
				if (box->UsesWorldOBB()) {
					target.shape = RaycastTarget::Shape::OBB;
					target.obb = box->GetWorldOBB();
				} else {
					target.shape = RaycastTarget::Shape::AABB;
					target.aabb = box->GetWorldAABB();
				}
			} else if (collider->GetShapeType() == ColliderShapeType::Capsule) {
				target.shape = RaycastTarget::Shape::Capsule;
				target.capsule = static_cast<const CapsuleColliderComponent*>(collider)->GetWorldCapsule();
			} else {
				target.shape = RaycastTarget::Shape::Sphere;
				target.sphere = collider->GetWorldSphere();
			}
			raycastTargets_.push_back(target);
		}
	}
}

bool Physics::RaycastTargetShape(const Segment& segment, const RaycastTarget& target, float* ratio) {
	switch (target.shape) {
	case RaycastTarget::Shape::AABB:
		return RaycastSegment(segment, target.aabb, *ratio);
	case RaycastTarget::Shape::OBB:
		return RaycastSegment(segment, target.obb, *ratio);
	case RaycastTarget::Shape::Capsule:
		return RaycastSegment(segment, target.capsule, *ratio);
	default:
		return RaycastSegment(segment, target.sphere, *ratio);
	}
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
