#include "Recoil.h"

#include <cmath>

using namespace KujataEngine;

Recoil::Recoil() : random_(std::random_device{}()) {
}

void Recoil::Start() {
	time_ = GetService<ITime>();
}

void Recoil::Update() {
	const float deltaTime = time_->GetDeltaTime();

	// フレームの長さによらず同じ速さで戻るように、指数で減らす。
	cameraKick_ = cameraKick_ * std::exp(-cameraKickRecoverSharpness * deltaTime);

	secondsSinceShot_ += deltaTime;
	const float scale = secondsSinceShot_ < firingSeconds ? firingRecoverScale : 1.0f;
	const float recover = recoverDistancePerSecond * scale * deltaTime;
	const float kickLength = Length(kickOffset_);
	if (kickLength <= recover) {
		kickOffset_ = {};
	} else {
		kickOffset_ = kickOffset_ * ((kickLength - recover) / kickLength);
	}
}

void Recoil::AddShot(const Vector3& direction, bool isAiming) {
	std::uniform_real_distribution<float> signedUnit(-1.0f, 1.0f);
	const float scale = isAiming ? aimingKickScale : 1.0f;

	// 撃った向きを奥、それに直角な床の上の向きを横として、毎回ばらばらに揺らす。
	const Vector3 side = {direction.z, 0.0f, -direction.x};
	const float forward = kickForwardDistance + signedUnit(random_) * kickForwardJitter;
	const float sideways = signedUnit(random_) * kickSideJitter;
	kickOffset_ = kickOffset_ + (direction * forward + side * sideways) * scale;
	const float kickLength = Length(kickOffset_);
	if (kickLength > maxKickDistance) {
		kickOffset_ = kickOffset_ * (maxKickDistance / kickLength);
	}

	secondsSinceShot_ = 0.0f;
	cameraKick_ = cameraKick_ - direction * cameraKickDistance;
}

Vector3 Recoil::Apply(const Vector3& aimPoint) const {
	return aimPoint + kickOffset_;
}
