#include "AimSpread.h"

#include "Core/Math/Matrix4x4.h"

#include <algorithm>
#include <numbers>

using namespace KujataEngine;

AimSpread::AimSpread(ITime* time) : random_(std::random_device{}()) {
	time_ = time;
}

void AimSpread::Update() {
	const float deltaTime = time_->GetDeltaTime();
	secondsSinceShot_ += deltaTime;
	const float scale = secondsSinceShot_ < firingSeconds ? firingRecoverScale : 1.0f;
	bloomDegrees_ = std::max(0.0f, bloomDegrees_ - recoverDegreesPerSecond * scale * deltaTime);
}

void AimSpread::AddShot() {
	// 上限を超えて溜めると、撃つのをやめてもしばらく戻らなくなる。
	bloomDegrees_ = std::min(bloomDegrees_ + shotDegrees, maxDegrees);
	secondsSinceShot_ = 0.0f;
}

float AimSpread::GetHalfAngle(float moveRatio, bool isAiming) const {
	float degrees = baseDegrees + moveDegrees * std::clamp(moveRatio, 0.0f, 1.0f) + bloomDegrees_;
	if (isAiming) {
		degrees *= aimingScale;
	}
	degrees = std::min(degrees, maxDegrees);
	return degrees * std::numbers::pi_v<float> / 180.0f;
}

Vector3 AimSpread::Scatter(const Vector3& direction, float halfAngle) {
	if (halfAngle <= 0.0f) {
		return direction;
	}
	std::uniform_real_distribution<float> angle(-halfAngle, halfAngle);
	return TransformNormal(direction, MakeRotateYMatrix(angle(random_)));
}
