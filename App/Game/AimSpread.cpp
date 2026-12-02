#include "AimSpread.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace KujataEngine;

AimSpread::AimSpread() : random_(std::random_device{}()) {
}

void AimSpread::Start() {
	time_ = GetService<ITime>();
}

void AimSpread::Update() {
	const float deltaTime = time_->GetDeltaTime();
	const float targetRadius = isAiming_ ? aimingRadius : hipRadius;

	// 置いた最初のフレームは、寄せずにそのままの大きさから始める。
	if (!hasBaseRadius_) {
		baseRadius_ = targetRadius;
		hasBaseRadius_ = true;
	}

	// フレームの長さによらず同じ速さで寄るように、指数で近づける。
	baseRadius_ = targetRadius + (baseRadius_ - targetRadius) * std::exp(-aimSharpness * deltaTime);

	secondsSinceShot_ += deltaTime;
	if (secondsSinceShot_ >= bloomRecoverDelay) {
		bloomRadius_ = std::max(0.0f, bloomRadius_ - bloomRecoverPerSecond * deltaTime);
	}
}

void AimSpread::AddShot() {
	bloomRadius_ = std::min(bloomRadius_ + bloomPerShot, maxBloom);
	secondsSinceShot_ = 0.0f;
}

Vector3 AimSpread::PickPoint(const Vector3& center, float radius) {
	std::uniform_real_distribution<float> unit(0.0f, 1.0f);

	// 半径をそのまま一様に選ぶと中心に寄るので、平方根を取って円の中で一様にする。
	const float distance = radius * std::sqrt(unit(random_));
	const float angle = 2.0f * std::numbers::pi_v<float> * unit(random_);
	return center + Vector3{std::cos(angle) * distance, 0.0f, std::sin(angle) * distance};
}
