#include "HiddenOutsideVision.h"

#include "SceneGraph/GameObject.h"

#include <algorithm>

using namespace KujataEngine;

HiddenOutsideVision::HiddenOutsideVision(const PlayerVision* vision, const ColliderComponent* collider, MeshRenderer* renderer) {
	vision_ = vision;
	collider_ = collider;
	renderer_ = renderer;
}

void HiddenOutsideVision::Update() {
	// 当たり判定を囲む箱の、床の上での広いほうの幅の半分を、体の半径にする。
	const AABB bounds = collider_->GetWorldAABB();
	const Vector3 center = (bounds.min + bounds.max) * 0.5f;
	const float radius = std::max(bounds.max.x - bounds.min.x, bounds.max.z - bounds.min.z) * 0.5f;
	renderer_->SetEnabled(vision_->IsVisible(center, radius));
}
