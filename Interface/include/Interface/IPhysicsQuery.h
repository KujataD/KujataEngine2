#pragma once

#include "Core/Math/Vector3.h"

#include <cstdint>

namespace KujataEngine {

// ServiceRegistryに登録するときの名前。
const char* const kPhysicsQueryServiceName = "PhysicsQuery";

/// <summary>
/// 線が当たった所の情報。
/// </summary>
struct RaycastHit {
	// 当たった点。
	Vector3 point;

	// 線の始点から、当たった点までの距離。
	float distance;
};

/// <summary>
/// 当たり判定に、物を動かさずに問い合わせるための窓口。
/// </summary>
class IPhysicsQuery {
public:
	// Component::GetServiceが型から引く名前。
	static inline const char* const kServiceName = kPhysicsQueryServiceName;

	virtual ~IPhysicsQuery() = default;

	/// <summary>
	/// originからdirectionへmaxDistanceまで線を伸ばし、最初に当たった所をhitに入れてtrueを返す。
	/// directionは長さ1のベクトル。layerMaskに入っているLayerの、トリガーでない当たり判定だけを調べる。
	/// 当たり判定の位置はフレームの更新と物理の後にまとめて読むので、同じフレームの更新の中で動かした分はまだ反映されない。
	/// </summary>
	virtual bool Raycast(const Vector3& origin, const Vector3& direction, float maxDistance, uint32_t layerMask, RaycastHit* hit) = 0;
};

} // namespace KujataEngine
