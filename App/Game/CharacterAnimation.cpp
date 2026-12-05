#include "CharacterAnimation.h"

#include "SceneGraph/GameObject.h"

using namespace KujataEngine;

CharacterAnimation::CharacterAnimation(Animator* animator, const PlayerController* controller, const Recoil* recoil) {
	animator_ = animator;
	controller_ = controller;
	recoil_ = recoil;
}

void CharacterAnimation::Start() {
	time_ = GetService<ITime>();

	// 付ける順によらず見つかるように、全部付け終わった後で探す。
	health_ = GetOwner()->GetComponent<Health>();
	previousPosition_ = GetOwner()->GetTransform().translation_;
	animator_->Play(kIdleAnimation, true, 0.0f);
}

void CharacterAnimation::Update() {
	// 倒れた後はほかを選ばず、最後の姿勢で止める。
	if (health_ != nullptr && !health_->IsAlive()) {
		animator_->ClearBoneOverride();
		animator_->Play(kDieAnimation, false, fadeSeconds);
		return;
	}

	const Vector3 position = GetOwner()->GetTransform().translation_;
	const float deltaTime = time_->GetDeltaTime();

	// 時間が止まっている間は速さが求まらないので、今のアニメーションのままにする。
	if (deltaTime <= 0.0f) {
		return;
	}

	Vector3 moved = position - previousPosition_;
	moved.y = 0.0f;
	const float speed = Length(moved) / deltaTime;
	previousPosition_ = position;

	// 撃つ、構える、走る、歩く、止まるの順に、当てはまった最初の物を選ぶ。
	const char* animation = kIdleAnimation;
	if (recoil_ != nullptr && recoil_->IsFiring()) {
		animation = kShootAnimation;
	} else if (controller_ != nullptr && controller_->IsAiming()) {
		animation = kAimAnimation;
	} else if (controller_ != nullptr && controller_->IsSprinting()) {
		animation = kSprintAnimation;
	} else if (speed > walkSpeedThreshold) {
		animation = kWalkAnimation;
	}
	animator_->Play(animation, true, fadeSeconds);

	// 銃口から弾が出るように、止まる・歩くの間も、銃を持つ腕は構えたままにする。
	if (animation == kIdleAnimation || animation == kWalkAnimation) {
		animator_->SetBoneOverride(kGunArmBone, kAimAnimation);
	} else {
		animator_->ClearBoneOverride();
	}
}
