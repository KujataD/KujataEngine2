#pragma once

#include "Core/Math/Matrix4x4.h"
#include "Core/Math/Vector3.h"
#include "GunModel.h"
#include "Interface/AssetHandle.h"
#include "Interface/IRenderable.h"
#include "Renderer/Animator.h"
#include "SceneGraph/Component.h"

#include <numbers>

/// <summary>
/// 同じGameObjectのキャラクターの右手に、モデルを持たせて描く部品。右腕の骨の動きに付いていく。
/// </summary>
class HeldModelRenderer : public KujataEngine::Component, public KujataEngine::IRenderable {
public:
	/// <summary>
	/// animatorは、持ち主のキャラクターを動かしている部品。
	/// </summary>
	HeldModelRenderer(const KujataEngine::Animator* animator);

	/// <summary>
	/// 手に持つ物を決める。modelは読み込んだモデルで、gunはその持ち方。
	/// </summary>
	void SetModel(const KujataEngine::ModelHandles& model, const GunModel& gun);

	/// <summary>
	/// 今の姿勢と向きでの、銃口の世界の位置を返す。まだ手の位置が分からなければfalseを返す。
	/// </summary>
	bool GetMuzzlePosition(KujataEngine::Vector3* position) const;

	/// <summary>
	/// 銃身をまっすぐ延ばした線が、指定の点の上を通るようになる、持ち主のY軸の向きを返す。単位はラジアン。
	/// まだ手の位置が分からないか、点が持ち主の真上にあって向きが決まらなければfalseを返す。
	/// </summary>
	bool GetYawToAim(const KujataEngine::Vector3& target, float* yaw) const;

	void SubmitRender(KujataEngine::IRenderQueue* renderQueue) override;

	// 読み込んだときの姿勢での、右手の位置で、キャラクターのモデルの長さ。
	KujataEngine::Vector3 handPosition = {0.33f, 0.27f, 0.0f};

	// 銃のモデルの銃口はZの負の向きなので、前へ向けるために回す角度で、単位はラジアン。
	float modelYaw = std::numbers::pi_v<float>;

	// 読み込んだときの姿勢で持たせる向きで、構えたときに銃口が前を向くようにする。単位はラジアン。
	float holdYaw = std::numbers::pi_v<float> / 3.0f;

private:
	// これより近い点は、この距離にあるとして向きを決め、体が大きくひねれないようにする。
	static constexpr float kMinYawAimDistance = 1.0f;

	/// <summary>
	/// 銃のモデルの座標を持ち主のモデルの座標へ写す行列を作る。まだ手の位置が分からなければfalseを返す。
	/// </summary>
	bool MakeGunLocalMatrix(KujataEngine::Matrix4x4* local) const;

	/// <summary>
	/// 銃のモデルの座標を世界の座標へ写す行列を作る。まだ手の位置が分からなければfalseを返す。
	/// </summary>
	bool MakeGunWorldMatrix(KujataEngine::Matrix4x4* world) const;

	// 持つ手の骨の名前。
	static constexpr const char* kHandBone = "arm-right";

	const KujataEngine::Animator* animator_;
	KujataEngine::ModelHandles model_ = {};
	GunModel gun_;
	bool hasModel_ = false;
};
