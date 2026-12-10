#pragma once

#include "SceneGraph/Scene.h"
#include "Core/IModule.h"
#include "Interface/IPhysicsQuery.h"
#include "Interface/ITime.h"
#include "SceneCollisionSystem.h"
#include "Core/Geometry/AABB.h"
#include "Core/Geometry/Segment.h"
#include "Core/Geometry/Shapes.h"

#include <vector>

namespace KujataEngine {

/// <summary>
/// Sceneの剛体を動かして、衝突の検出と通知をし、当たり判定への問い合わせに答えるモジュール。
/// </summary>
class Physics : public IModule, public IPhysicsQuery {
public:
	std::vector<std::string> GetProvidedServices() override;
	std::vector<std::string> GetRequiredServices() override;
	void Startup(ServiceRegistry& services, FrameLoop& frameLoop) override;

	bool Raycast(const Vector3& origin, const Vector3& direction, float maxDistance, uint32_t layerMask, RaycastHit* hit) override;

private:
	/// <summary>
	/// 経過時間を貯めて、1/60秒たまるごとにStepを1回進める。
	/// </summary>
	void Advance();

	void Step();

	/// <summary>
	/// 線を当てる候補の、ワールドでの形を覚えた物。
	/// </summary>
	struct RaycastTarget {
		const ColliderComponent* collider = nullptr;
		enum class Shape { AABB, OBB, Capsule, Sphere } shape = Shape::Sphere;
		AABB aabb = {};
		OBB obb = {};
		Capsule capsule = {};
		Sphere sphere = {};
	};

	/// <summary>
	/// 線を当てる候補と形を集め直す。物の数が変わったか、印が付いているときだけ集める。
	/// </summary>
	void RefreshRaycastTargets();

	static bool RaycastTargetShape(const Segment& segment, const RaycastTarget& target, float* ratio);

	Scene* scene_ = nullptr;
	ITime* time_ = nullptr;
	SceneCollisionSystem collisionSystem_;
	float accumulatedTime_ = 0.0f;

	// 線を当てる候補で、形は集めたときの位置のまま。有効かどうかやLayerは線を飛ばすときに調べる。
	std::vector<RaycastTarget> raycastTargets_;
	// 集めたときの物の数で、増えたら集め直す。
	size_t raycastObjectCount_ = 0;
	bool isRaycastTargetsDirty_ = true;
};

} // namespace KujataEngine
