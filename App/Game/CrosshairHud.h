#pragma once

#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "PlayerController.h"
#include "Recoil.h"
#include "Renderer/SpriteRenderer.h"
#include "SceneGraph/Component.h"
#include "SceneGraph/WorldTransform.h"
#include "Weapon.h"

/// <summary>
/// 照準の画像を、反動でずれた狙いの先に散らばりの大きさで置き、横に残りの弾のバーを置く。構えている間と腰だめで照準を替える。
/// 画像はキャラクターより上の高さに置き、カメラから見てマウスと重なる位置へずらす。
/// </summary>
class CrosshairHud : public KujataEngine::Component {
public:
	/// <summary>
	/// 渡すスプライトは、それぞれ別のGameObjectに付いていて、このコンポーネントが毎フレーム動かす。
	/// </summary>
	CrosshairHud(PlayerController* player, Weapon* weapon, Recoil* recoil, const KujataEngine::WorldTransform* camera, KujataEngine::SpriteRenderer* centerDot, KujataEngine::SpriteRenderer* aimingRing, KujataEngine::SpriteRenderer* hipRing, KujataEngine::SpriteRenderer* ammoBack, KujataEngine::SpriteRenderer* ammoFill);

	void Update() override;

	// 照準の色。
	KujataEngine::Vector4 normalColor = {1.0f, 1.0f, 1.0f, 0.9f};

	// 構えている間の照準の色。
	KujataEngine::Vector4 aimingColor = {1.0f, 0.7f, 0.25f, 1.0f};

	// リロード中と、走って撃てないときの色。
	KujataEngine::Vector4 blockedColor = {1.0f, 0.3f, 0.25f, 0.9f};

	// 残りの弾のバーの、撃って空いた所の色。
	KujataEngine::Vector4 ammoEmptyColor = {0.1f, 0.1f, 0.1f, 0.7f};

	// 照準の画像を置く高さで、キャラクターに隠れないように背より上にする。
	float hudHeight = 1.2f;

	// 中心の点の画像の、床の上で見える大きさで、点は画像の真ん中の小さな部分だけ。
	float centerDotSize = 1.2f;

	// 散らばりの輪の半径の下限で、狙いが定まっていても輪が見えるようにする。
	float minRingRadius = 0.2f;

	// 残りの弾のバーの、満タンのときの長さと太さ。
	float ammoBarLength = 1.0f;
	float ammoBarWidth = 0.08f;

	// 輪の右から、残りの弾のバーまでの距離。
	float ammoBarGap = 0.2f;

private:
	// 散らばりの照準の画像の幅のうち、目盛りの外側までが占める割合。
	static constexpr float kAimingRingImageRatio = 0.85f;
	static constexpr float kHipRingImageRatio = 0.9f;

	/// <summary>
	/// スプライトを出すか隠すかをまとめて決め、散らばりの照準は構えているかで片方だけ出す。
	/// </summary>
	void SetVisible(bool isVisible, bool isAiming);

	/// <summary>
	/// 床の上の点を、カメラから見て同じ位置に見えるhudHeightの高さの点へずらし、そのときの縮む割合も返す。
	/// </summary>
	KujataEngine::Vector3 LiftToHudHeight(const KujataEngine::Vector3& groundPoint, float* scale) const;

	/// <summary>
	/// スプライトを床の点の上へ置き、床の上で見える大きさにする。
	/// </summary>
	void PlaceSprite(KujataEngine::SpriteRenderer* sprite, const KujataEngine::Vector3& groundPoint, float width, float height, const KujataEngine::Vector4& color);

	PlayerController* player_;
	Weapon* weapon_;
	Recoil* recoil_;
	const KujataEngine::WorldTransform* camera_;
	KujataEngine::SpriteRenderer* centerDot_;
	KujataEngine::SpriteRenderer* aimingRing_;
	KujataEngine::SpriteRenderer* hipRing_;
	KujataEngine::SpriteRenderer* ammoBack_;
	KujataEngine::SpriteRenderer* ammoFill_;
};
