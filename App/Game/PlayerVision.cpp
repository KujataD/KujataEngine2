#include "PlayerVision.h"

#include "Health.h"
#include "SceneGraph/GameObject.h"

#include <cmath>
#include <numbers>

using namespace KujataEngine;

PlayerVision::PlayerVision(uint32_t blockLayerMask) {
	blockLayerMask_ = blockLayerMask;
}

void PlayerVision::Start() {
	physicsQuery_ = GetService<IPhysicsQuery>();
	lineRenderer_ = GetService<ILineRenderer>();
	health_ = GetOwner()->GetComponent<Health>();
}

void PlayerVision::Update() {
	if (showsOutline && !IsOwnerDead()) {
		SubmitOutline();
	}
}

bool PlayerVision::IsVisible(const Vector3& center, float radius) const {
	if (IsOwnerDead()) {
		return true;
	}
	if (IsPointVisible(center)) {
		return true;
	}

	Vector3 toCenter = center - GetOwner()->GetTransform().translation_;
	toCenter.y = 0.0f;
	const float distance = Length(toCenter);
	if (distance <= 0.001f) {
		return true;
	}

	// 中心が隠れていても、自機から見た左右の端か手前の端が見えれば、体の一部が見えている。
	const Vector3 direction = toCenter * (1.0f / distance);
	const Vector3 side = {direction.z, 0.0f, -direction.x};
	return IsPointVisible(center + side * radius) || IsPointVisible(center - side * radius) || IsPointVisible(center - direction * radius);
}

bool PlayerVision::IsOwnerDead() const {
	return health_ != nullptr && !health_->IsAlive();
}

bool PlayerVision::IsPointVisible(const Vector3& point) const {
	const Vector3 eye = GetOwner()->GetTransform().translation_ + Vector3{0.0f, eyeHeight, 0.0f};
	Vector3 toPoint = point - GetOwner()->GetTransform().translation_;
	toPoint.y = 0.0f;
	const float distance = Length(toPoint);

	// 自機と重なるほど近い点は、向きが決まらないので見えるとする。
	if (distance <= 0.001f) {
		return true;
	}
	const Vector3 direction = toPoint * (1.0f / distance);

	// 近くの円の外では、扇形の距離と角度の中にあるかを調べる。
	if (distance > nearRadius) {
		if (distance > range || Dot(direction, GetForward()) < std::cos(halfAngle)) {
			return false;
		}
	}

	// 点までの間に壁があれば、遮られている。
	return !physicsQuery_->Raycast(eye, direction, distance, blockLayerMask_, nullptr);
}

Vector3 PlayerVision::GetForward() const {
	// PlayerControllerが、Zの正の向きを0としたY軸の回転で向きを決めている。
	const float yaw = GetOwner()->GetTransform().rotation_.y;
	return {std::sin(yaw), 0.0f, std::cos(yaw)};
}

Vector3 PlayerVision::CastToEdge(const Vector3& eye, float yaw, float maxDistance) const {
	const Vector3 direction = {std::sin(yaw), 0.0f, std::cos(yaw)};
	RaycastHit hit = {};
	if (physicsQuery_->Raycast(eye, direction, maxDistance, blockLayerMask_, &hit)) {
		return hit.point;
	}
	return eye + direction * maxDistance;
}

void PlayerVision::SubmitOutline() const {
	const Vector3 eye = GetOwner()->GetTransform().translation_ + Vector3{0.0f, eyeHeight, 0.0f};
	const float yaw = GetOwner()->GetTransform().rotation_.y;

	// 扇形は、左の端から右の端まで縁をつなぎ、両端を目とつなぐ。
	Vector3 previous = eye;
	for (int i = 0; i <= kFanRayCount; i++) {
		const float ratio = static_cast<float>(i) / static_cast<float>(kFanRayCount);
		const Vector3 edge = CastToEdge(eye, yaw - halfAngle + halfAngle * 2.0f * ratio, range);
		lineRenderer_->SubmitLine(previous, edge, outlineColor, false);
		previous = edge;
	}
	lineRenderer_->SubmitLine(previous, eye, outlineColor, false);

	// 近くの円は、扇形の外の側だけを回る。
	const float outsideAngle = 2.0f * std::numbers::pi_v<float> - halfAngle * 2.0f;
	previous = CastToEdge(eye, yaw + halfAngle, nearRadius);
	for (int i = 1; i <= kNearRayCount; i++) {
		const float ratio = static_cast<float>(i) / static_cast<float>(kNearRayCount);
		const Vector3 edge = CastToEdge(eye, yaw + halfAngle + outsideAngle * ratio, nearRadius);
		lineRenderer_->SubmitLine(previous, edge, outlineColor, false);
		previous = edge;
	}
}
