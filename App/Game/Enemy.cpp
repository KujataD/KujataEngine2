#include "Enemy.h"

#include "Core/Math/Noise.h"
#include "Physics/ColliderComponent.h"
#include "Physics/RigidbodyComponent.h"

#include <algorithm>
#include <cmath>

using namespace KujataEngine;

Enemy::Enemy(Weapon* weapon, GameObject* target, const NavGrid* navGrid, float noiseSeed) {
	weapon_ = weapon;
	target_ = target;
	navGrid_ = navGrid;
	noiseSeed_ = noiseSeed;
}

void Enemy::Start() {
	time_ = GetService<ITime>();
	physicsQuery_ = GetService<IPhysicsQuery>();
	lineRenderer_ = GetService<ILineRenderer>();

	// 付ける順によらず見つかるように、全部付け終わった後で探す。
	health_ = GetOwner()->GetComponent<Health>();
	targetHealth_ = target_->GetComponent<Health>();
}

void Enemy::Update() {
	GameObject* owner = GetOwner();
	if (health_ != nullptr && !health_->IsAlive()) {
		UpdateDead();
		return;
	}

	// 倒れた相手は止まっているので、動かず撃たない。
	if (targetHealth_ != nullptr && !targetHealth_->IsAlive()) {
		return;
	}

	if (showsPath) {
		SubmitPathLines();
	}
	if (isFrozen) {
		return;
	}

	// 相手への水平な向きで、移動と弾の両方に使う。
	Vector3 toTarget = target_->GetTransform().translation_ - owner->GetTransform().translation_;
	toTarget.y = 0.0f;
	const float targetDistance = Length(toTarget);
	if (targetDistance < kMinAimDistance) {
		return;
	}
	const Vector3 aimDirection = Normalize(toTarget);

	// 相手が見えていて、近いか、まっすぐ歩いて行ければ、直接向かう。そうでなければ道順をたどる。
	const bool hasSight = HasSight();
	const bool isDirect = hasSight && (targetDistance <= keepDistance || navGrid_->IsStraightWalkable(owner->GetTransform().translation_, target_->GetTransform().translation_));
	if (isDirect) {
		// 次に隠れたときに、すぐ道順を調べるようにする。
		path_.clear();
		repathRemainingSeconds_ = 0.0f;
		FaceTowards(aimDirection);
		Move(aimDirection, targetDistance);
	} else {
		isChasing_ = true;
		const Vector3 moveDirection = MoveAlongPath();
		if (hasSight) {
			FaceTowards(aimDirection);
		} else if (Length(moveDirection) > 0.0f) {
			FaceTowards(moveDirection);
		}
	}

	// 見えている間は、Weaponの間隔ごとに撃ち続ける。
	if (hasSight) {
		weapon_->TryFire(target_->GetTransform().translation_);
	}
}

void Enemy::SubmitPathLines() const {
	// 床に埋もれないように、少し浮かせて出す。
	const Vector3 lift = {0.0f, 0.1f, 0.0f};
	Vector3 start = GetOwner()->GetTransform().translation_ + lift;
	for (size_t i = nextPathIndex_; i < path_.size(); i++) {
		const Vector3 end = path_[i] + lift;
		lineRenderer_->SubmitLine(start, end, {0.2f, 1.0f, 0.3f, 1.0f}, false);
		start = end;
	}
}

bool Enemy::HasSight() const {
	const Vector3 eye = GetOwner()->GetTransform().translation_ + Vector3{0.0f, eyeHeight, 0.0f};
	Vector3 toTarget = target_->GetTransform().translation_ - GetOwner()->GetTransform().translation_;
	toTarget.y = 0.0f;
	const float distance = Length(toTarget);
	if (distance < kMinAimDistance) {
		return true;
	}
	return !physicsQuery_->Raycast(eye, toTarget * (1.0f / distance), distance, sightLayerMask, nullptr);
}

Vector3 Enemy::MoveAlongPath() {
	const float deltaTime = time_->GetDeltaTime();
	WorldTransform& transform = GetOwner()->GetTransform();
	const Vector3 targetPosition = target_->GetTransform().translation_;

	repathRemainingSeconds_ -= deltaTime;
	if (repathRemainingSeconds_ <= 0.0f) {
		repathRemainingSeconds_ = repathSeconds;
		path_ = navGrid_->FindPath(transform.translation_, targetPosition);
		nextPathIndex_ = 0;
	}

	// ジグザグに歩かないように、まっすぐ行ける先の点があれば手前の点を飛ばす。
	while (nextPathIndex_ + 1 < path_.size() && navGrid_->IsStraightWalkable(transform.translation_, path_[nextPathIndex_ + 1])) {
		nextPathIndex_++;
	}

	// 道順がないか使い切ったら、相手へ直接向かう。
	Vector3 toDestination;
	while (true) {
		const bool hasPoint = nextPathIndex_ < path_.size();
		toDestination = (hasPoint ? path_[nextPathIndex_] : targetPosition) - transform.translation_;
		toDestination.y = 0.0f;
		if (!hasPoint || Length(toDestination) > kArriveDistance) {
			break;
		}
		nextPathIndex_++;
	}

	const float distance = Length(toDestination);
	if (distance < kMinAimDistance) {
		return {};
	}
	const Vector3 direction = toDestination * (1.0f / distance);
	transform.translation_ += direction * std::min(chaseSpeed * deltaTime, distance);
	return direction;
}

void Enemy::FaceTowards(const Vector3& direction) {
	// Zの正の向きを0とした角度に、モデルのずれを足す。
	GetOwner()->GetTransform().rotation_.y = std::atan2(direction.x, direction.z) + kModelYawOffset;
}

void Enemy::UpdateDead() {
	GameObject* owner = GetOwner();
	if (ColliderComponent* collider = owner->GetComponent<ColliderComponent>()) {
		collider->SetEnabled(false);
	}
	if (RigidbodyComponent* rigidbody = owner->GetComponent<RigidbodyComponent>()) {
		rigidbody->SetEnabled(false);
	}

	deadSeconds_ += time_->GetDeltaTime();
	if (deadSeconds_ >= corpseSeconds) {
		owner->Destroy();
	}
}

void Enemy::Move(const Vector3& aimDirection, float targetDistance) {
	const float deltaTime = time_->GetDeltaTime();
	elapsedSeconds_ += deltaTime;

	const float noiseTime = elapsedSeconds_ * wanderFrequency;
	const Vector3 wander = {
	    PerlinNoise(noiseTime, noiseSeed_),
	    0.0f,
	    PerlinNoise(noiseTime, noiseSeed_ + kAxisRowOffset),
	};

	// 止まる距離のヒステリシス
	if (isChasing_) {
		isChasing_ = targetDistance > keepDistance;
	} else {
		isChasing_ = targetDistance > keepDistance + resumeMargin;
	}
	const float chase = isChasing_ ? chaseSpeed : 0.0f;

	const Vector3 velocity = aimDirection * chase + wander * wanderSpeed;
	GetOwner()->GetTransform().translation_ += velocity * deltaTime;
}
