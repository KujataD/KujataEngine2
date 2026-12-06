#include "StealthTakedown.h"

#include "Enemy.h"
#include "GameLayers.h"
#include "Health.h"
#include "SceneGraph/GameObject.h"
#include "SceneGraph/Scene.h"

#include <cmath>
#include <memory>

using namespace KujataEngine;

StealthTakedown::StealthTakedown(PlayerController* controller) {
	controller_ = controller;
}

void StealthTakedown::RegisterActions(IInputActions* inputActions) {
	inputActions->AddButton(kTakedownAction);
	inputActions->BindKey(kTakedownAction, Key::F);
}

void StealthTakedown::Start() {
	inputActions_ = GetService<IInputActions>();
	time_ = GetService<ITime>();
}

void StealthTakedown::Update() {
	if (controller_->IsDead()) {
		return;
	}

	// 倒している間は動けず、終わったら動けるようにする。
	if (remainingSeconds_ > 0.0f) {
		remainingSeconds_ -= time_->GetDeltaTime();
		if (remainingSeconds_ <= 0.0f) {
			controller_->isLocked = false;
		}
		return;
	}

	if (inputActions_->IsPressed(kTakedownAction) && TakeDownNearestEnemy()) {
		remainingSeconds_ = takedownSeconds;
		controller_->isLocked = true;
	}
}

bool StealthTakedown::TakeDownNearestEnemy() {
	const Vector3 playerPosition = GetOwner()->GetTransform().translation_;
	Health* nearestHealth = nullptr;
	float nearestDistance = range;

	// Sceneに名前やタグの検索がないので、Layerで敵を見分ける。
	for (const std::unique_ptr<GameObject>& gameObject : GetScene()->GetGameObjects()) {
		if (gameObject->GetLayer() != GameLayer::kEnemy || gameObject->IsDestroyed()) {
			continue;
		}
		Enemy* enemy = gameObject->GetComponent<Enemy>();
		Health* health = gameObject->GetComponent<Health>();
		if (enemy == nullptr || health == nullptr || !health->IsAlive() || enemy->GetState() == EnemyState::Attack) {
			continue;
		}

		Vector3 toPlayer = playerPosition - gameObject->GetTransform().translation_;
		toPlayer.y = 0.0f;
		const float distance = Length(toPlayer);
		if (distance > nearestDistance) {
			continue;
		}

		// 敵の向きと反対側にいる、真後ろの扇に入っているときだけ倒せる。
		if (distance > 0.01f && Dot(toPlayer * (1.0f / distance), enemy->GetForward()) > -std::cos(backHalfAngle)) {
			continue;
		}
		nearestDistance = distance;
		nearestHealth = health;
	}

	if (nearestHealth == nullptr) {
		return false;
	}
	nearestHealth->Damage(nearestHealth->GetMaxHP());
	return true;
}
