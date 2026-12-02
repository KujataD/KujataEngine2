#pragma once

#include "Core/Math/Vector3.h"
#include "SceneGraph/Component.h"

#include <random>

/// <summary>
/// 弾の散らばりで、照準の点を中心にした円の中へばらばらに飛ばす。
/// </summary>
class AimSpread : public KujataEngine::Component {
public:
	AimSpread();

	/// <summary>
	/// 散らばりの円の半径を返す。
	/// </summary>
	float GetRadius(bool isAiming) const { return isAiming ? aimingRadius : hipRadius; }

	/// <summary>
	/// centerを中心にした半径radiusの床の上の円から、ばらばらに1点選ぶ。
	/// </summary>
	KujataEngine::Vector3 PickPoint(const KujataEngine::Vector3& center, float radius);

	// 腰だめと、構えているときの散らばりの円の半径。
	float hipRadius = 0.35f;
	float aimingRadius = 0.2f;

private:
	std::mt19937 random_;
};
