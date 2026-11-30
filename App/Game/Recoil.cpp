#include "Recoil.h"

#include "Core/Math/Matrix4x4.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace KujataEngine;

Recoil::Recoil(ITime* time) : random_(std::random_device{}()) {
	time_ = time;
}

void Recoil::Update() {
	const float deltaTime = time_->GetDeltaTime();

	// フレームの長さによらず同じ速さで戻るように、指数で減らす。
	cameraKick_ = cameraKick_ * std::exp(-cameraKickRecoverSharpness * deltaTime);
	bodyKickVelocity_ = bodyKickVelocity_ * std::exp(-bodyKickRecoverSharpness * deltaTime);

	secondsSinceShot_ += deltaTime;
	const float scale = secondsSinceShot_ < firingSeconds ? firingRecoverScale : 1.0f;
	const float recover = recoverDegreesPerSecond * scale * deltaTime;
	if (std::abs(kickDegrees_) <= recover) {
		kickDegrees_ = 0.0f;
	} else {
		kickDegrees_ -= kickDegrees_ > 0.0f ? recover : -recover;
	}
}

void Recoil::AddShot(const Vector3& direction, bool isAiming) {
	std::uniform_real_distribution<float> unit(0.0f, 1.0f);

	// 毎発ばらばらに振ると打ち消し合うので、同じ向きへ続けて跳ねさせ、ときどき入れ替える。
	if (unit(random_) < sideFlipChance) {
		side_ = -side_;
	}
	const float jitter = (unit(random_) * 2.0f - 1.0f) * kickJitterDegrees;
	const float scale = isAiming ? aimingKickScale : 1.0f;
	kickDegrees_ = std::clamp(kickDegrees_ + (side_ * kickDegrees + jitter) * scale, -maxKickDegrees, maxKickDegrees);

	// 上限に着いたら、反対へ跳ね返らせて端に張り付かせない。
	if (std::abs(kickDegrees_) >= maxKickDegrees) {
		side_ = kickDegrees_ > 0.0f ? -1.0f : 1.0f;
	}

	secondsSinceShot_ = 0.0f;
	cameraKick_ = cameraKick_ - direction * cameraKickDistance;
	bodyKickVelocity_ = bodyKickVelocity_ - direction * (bodyKickSpeed * scale);
}

Vector3 Recoil::Apply(const Vector3& direction) const {
	return TransformNormal(direction, MakeRotateYMatrix(GetKickAngle()));
}

float Recoil::GetKickAngle() const {
	return kickDegrees_ * std::numbers::pi_v<float> / 180.0f;
}
