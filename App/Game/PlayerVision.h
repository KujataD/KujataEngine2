#pragma once

#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "Health.h"
#include "Interface/ILineRenderer.h"
#include "Interface/IPhysicsQuery.h"
#include "Interface/IRenderQueue.h"
#include "Interface/IRenderable.h"
#include "SceneGraph/Component.h"

#include <cstdint>

// d3d12.hまで読み込まないように、クラスの名前だけを伝える。
class VisionShadePass;

/// <summary>
/// 自機の視界で、向いている側の扇形と、すぐ近くの円の中のうち、壁に遮られていない所が見える。
/// </summary>
class PlayerVision : public KujataEngine::Component, public KujataEngine::IRenderable {
public:
	/// <summary>
	/// blockLayerMaskは、視界を遮る物のLayerのマスク。
	/// </summary>
	PlayerVision(uint32_t blockLayerMask);

	void Start() override;
	void Update() override;

	/// <summary>
	/// 今の視界の形を調べて、外を暗くする工程へ渡す。自機が倒れた後は渡さない。
	/// </summary>
	void SubmitRender(KujataEngine::IRenderQueue* renderQueue) override;

	/// <summary>
	/// 床の上の、centerを中心にした半径radiusの円が、一部でも今の視界に入っていればtrueを返す。自機が倒れた後は、どこでもtrueを返す。
	/// </summary>
	bool IsVisible(const KujataEngine::Vector3& center, float radius) const;

	// 扇形の、向いている向きから片側への角度で、単位はラジアン。
	float halfAngle = 0.9f;

	// 扇形の中で見える距離。
	float range = 14.0f;

	// 向きに関係なく見える、すぐ近くの円の半径。
	float nearRadius = 2.5f;

	// 線を飛ばす高さで、自機の足元からの高さ。
	float eyeHeight = 0.5f;

	// 壁に当たった所から、奥へ明るくする距離で、壁そのものが暗くならないようにする。
	float wallRevealDepth = 0.5f;

	// 視界の形を線で出すかどうかと、その色。
	bool showsOutline = false;
	KujataEngine::Vector4 outlineColor = {1.0f, 0.9f, 0.4f, 0.5f};

private:
	// 視界の形を線で出すときに、扇形と近くの円のそれぞれで飛ばす線の数。
	static constexpr int kFanRayCount = 48;
	static constexpr int kNearRayCount = 24;

	/// <summary>
	/// 同じGameObjectのHealthがなくなっていればtrueを返す。
	/// </summary>
	bool IsOwnerDead() const;

	/// <summary>
	/// 床の上の点が、今の視界に入っていればtrueを返す。
	/// </summary>
	bool IsPointVisible(const KujataEngine::Vector3& point) const;

	/// <summary>
	/// 自機が向いている、床の上の向きを返す。
	/// </summary>
	KujataEngine::Vector3 GetForward() const;

	/// <summary>
	/// 目の位置から床の上の向きへ線を飛ばし、壁かmaxDistanceで止まった点を返す。
	/// </summary>
	KujataEngine::Vector3 CastToEdge(const KujataEngine::Vector3& eye, float yaw, float maxDistance) const;

	/// <summary>
	/// 視界の縁を線でつないで出す。
	/// </summary>
	void SubmitOutline() const;

	KujataEngine::IPhysicsQuery* physicsQuery_ = nullptr;
	KujataEngine::ILineRenderer* lineRenderer_ = nullptr;
	uint32_t blockLayerMask_;

	VisionShadePass* visionShade_ = nullptr;

	// 同じGameObjectのHealthで、付いていなければnullptr。
	const Health* health_ = nullptr;
};
