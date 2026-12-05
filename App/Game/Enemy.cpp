#include "Enemy.h"

#include "Core/Math/Noise.h"
#include "Physics/ColliderComponent.h"
#include "Physics/RigidbodyComponent.h"

#include <cmath>

using namespace KujataEngine;

Enemy::Enemy(Weapon* weapon, GameObject* target, float noiseSeed) {
	weapon_ = weapon;
	target_ = target;
	noiseSeed_ = noiseSeed;
}

void Enemy::Start() {
	time_ = GetService<ITime>();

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

	// 相手への水平な向きで、移動と弾の両方に使う。
	Vector3 toTarget = target_->GetTransform().translation_ - owner->GetTransform().translation_;
	toTarget.y = 0.0f;
	const float targetDistance = Length(toTarget);
	if (targetDistance < kMinAimDistance) {
		return;
	}
	const Vector3 aimDirection = Normalize(toTarget);

	// Zの正の向きを0とした角度に、モデルのずれを足す。
	owner->GetTransform().rotation_.y = std::atan2(aimDirection.x, aimDirection.z) + kModelYawOffset;

	Move(aimDirection, targetDistance);

	// Weaponの間隔ごとに撃ち続ける。
	weapon_->TryFire(target_->GetTransform().translation_);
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
