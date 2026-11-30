#include "AimCamera.h"

#include "Core/Math/Interpolation.h"
#include "SceneGraph/GameObject.h"

#include <cmath>

using namespace KujataEngine;

AimCamera::AimCamera(IInputActions* inputActions, ITime* time, IWindow* window, PlayerController* player, Recoil* recoil) {
	inputActions_ = inputActions;
	time_ = time;
	window_ = window;
	player_ = player;
	recoil_ = recoil;
}

void AimCamera::Start() {
	followPosition_ = player_->GetOwner()->GetTransform().translation_ + offset;
	GetOwner()->GetTransform().translation_ = followPosition_;
}

void AimCamera::Update() {
	// フレームの長さによらず同じ速さで寄るように、指数で減らす。
	const float t = 1.0f - std::exp(-followSharpness * time_->GetDeltaTime());
	followPosition_ = Lerp(followPosition_, ComputeTargetPosition(), t);

	// 反動は追う速さで鈍らせず、そのまま足して蹴られた感じを出す。
	GetOwner()->GetTransform().translation_ = followPosition_ + recoil_->GetCameraKick();
}

Vector3 AimCamera::ComputeTargetPosition() const {
	const Vector3 playerPosition = player_->GetOwner()->GetTransform().translation_ + offset;

	const float width = static_cast<float>(window_->GetClientWidth());
	const float height = static_cast<float>(window_->GetClientHeight());
	if (width <= 0.0f || height <= 0.0f) {
		return playerPosition;
	}

	// 世界の位置から求めるとカメラが動くたびに目標も動くので、画面の中心からの割合で決める。
	const Vector2 mouse = inputActions_->GetMousePosition();
	const float halfHeight = height * 0.5f;
	Vector3 screenRatio = {(mouse.x - width * 0.5f) / halfHeight, 0.0f, (halfHeight - mouse.y) / halfHeight};
	const float ratioLength = Length(screenRatio);
	if (ratioLength > kMaxScreenRatio) {
		screenRatio = screenRatio * (kMaxScreenRatio / ratioLength);
	}

	const float lookAhead = player_->IsAiming() ? aimLookAhead : hipLookAhead;
	return playerPosition + screenRatio * lookAhead;
}
