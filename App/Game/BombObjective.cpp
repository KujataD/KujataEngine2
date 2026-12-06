#include "BombObjective.h"

#include "SceneGraph/GameObject.h"

#include <algorithm>
#include <cstdio>

using namespace KujataEngine;

BombObjective::BombObjective(const GameObject* player, PlayerController* controller, NoiseBoard* noiseBoard, const Vector3& bombPoint, const Vector3& exitPoint) {
	player_ = player;
	controller_ = controller;
	noiseBoard_ = noiseBoard;
	bombPoint_ = bombPoint;
	exitPoint_ = exitPoint;
}

void BombObjective::RegisterActions(IInputActions* inputActions) {
	inputActions->AddButton(kInteractAction);
	inputActions->BindKey(kInteractAction, Key::E);
}

void BombObjective::Start() {
	inputActions_ = GetService<IInputActions>();
	time_ = GetService<ITime>();
}

float BombObjective::DistanceTo(const Vector3& point) const {
	Vector3 toPoint = point - player_->GetTransform().translation_;
	toPoint.y = 0.0f;
	return Length(toPoint);
}

float BombObjective::GetPlantRatio() const {
	return plantSeconds > 0.0f ? std::clamp(plantElapsedSeconds_ / plantSeconds, 0.0f, 1.0f) : 1.0f;
}

float BombObjective::GetFuseRatio() const {
	if (phase_ == Phase::Ready || phase_ == Phase::Planting) {
		return 1.0f;
	}
	return fuseSeconds > 0.0f ? std::clamp(fuseRemainingSeconds_ / fuseSeconds, 0.0f, 1.0f) : 0.0f;
}

void BombObjective::Update() {
	if (phase_ == Phase::Escaped || phase_ == Phase::Exploded) {
		return;
	}

	if (phase_ == Phase::Ready || phase_ == Phase::Planting) {
		// 設置点の近くで押し続けている間だけ進み、離れるか離すと最初からやり直す。倒れていれば置けない。
		const bool isPlanting = !controller_->IsDead() && DistanceTo(bombPoint_) <= interactRadius && inputActions_->IsHeld(kInteractAction);
		controller_->isLocked = isPlanting;
		if (!isPlanting) {
			phase_ = Phase::Ready;
			plantElapsedSeconds_ = 0.0f;
			return;
		}

		phase_ = Phase::Planting;
		plantElapsedSeconds_ += time_->GetDeltaTime();
		noiseBoard_->Emit(bombPoint_, plantNoiseRadius, player_);
		if (plantElapsedSeconds_ >= plantSeconds) {
			phase_ = Phase::Planted;
			fuseRemainingSeconds_ = fuseSeconds;
			controller_->isLocked = false;
			printf("爆弾を置いた。起爆まで%.0f秒、脱出口へ\n", fuseSeconds);
		}
		return;
	}

	// 置いた後は、脱出点に着くか起爆するかで決まる。
	fuseRemainingSeconds_ -= time_->GetDeltaTime();
	if (DistanceTo(exitPoint_) <= exitRadius) {
		phase_ = Phase::Escaped;
	} else if (fuseRemainingSeconds_ <= 0.0f) {
		phase_ = Phase::Exploded;
	}
}
