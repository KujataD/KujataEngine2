#include "AimSpread.h"

#include <cmath>
#include <numbers>

using namespace KujataEngine;

AimSpread::AimSpread() : random_(std::random_device{}()) {
}

Vector3 AimSpread::PickPoint(const Vector3& center, float radius) {
	std::uniform_real_distribution<float> unit(0.0f, 1.0f);

	// 半径をそのまま一様に選ぶと中心に寄るので、平方根を取って円の中で一様にする。
	const float distance = radius * std::sqrt(unit(random_));
	const float angle = 2.0f * std::numbers::pi_v<float> * unit(random_);
	return center + Vector3{std::cos(angle) * distance, 0.0f, std::sin(angle) * distance};
}
