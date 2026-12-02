#pragma once

#include "Core/Math/Vector2.h"
#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "Interface/IWindow.h"
#include "PlayerController.h"
#include "Recoil.h"
#include "Renderer/Camera.h"
#include "Renderer/SpriteRenderer.h"
#include "SceneGraph/Component.h"
#include "Weapon.h"

/// <summary>
/// 照準の画像を、反動でずれた狙いの先が映る画面の位置に貼り、横に残りの弾のバーを置く。構えている間と腰だめで照準を替える。
/// 大きさと距離の単位は画面のピクセル。
/// </summary>
class CrosshairHud : public KujataEngine::Component {
public:
	/// <summary>
	/// 渡すスプライトは、それぞれ別のGameObjectに付いていて、このコンポーネントが毎フレーム動かす。
	/// </summary>
	CrosshairHud(PlayerController* player, Weapon* weapon, Recoil* recoil, const KujataEngine::Camera* camera, KujataEngine::IWindow* window, KujataEngine::SpriteRenderer* centerDot, KujataEngine::SpriteRenderer* aimingRing, KujataEngine::SpriteRenderer* hipRing, KujataEngine::SpriteRenderer* ammoBack, KujataEngine::SpriteRenderer* ammoFill);

	void Update() override;

	// 照準の色。
	KujataEngine::Vector4 normalColor = {1.0f, 1.0f, 1.0f, 0.9f};

	// 構えている間の照準の色。
	KujataEngine::Vector4 aimingColor = {1.0f, 0.7f, 0.25f, 1.0f};

	// リロード中と、走って撃てないときの色。
	KujataEngine::Vector4 blockedColor = {1.0f, 0.3f, 0.25f, 0.9f};

	// 残りの弾のバーの、撃って空いた所の色。
	KujataEngine::Vector4 ammoEmptyColor = {0.1f, 0.1f, 0.1f, 0.7f};

	// 中心の点の画像の大きさで、点は画像の真ん中の小さな部分だけ。
	float centerDotSize = 56.0f;

	// 腰だめと、構えているときの照準の輪の、目盛りの外側までの半径で、弾の散らばりとは別に決める。
	float hipRingRadius = 46.0f;
	float aimingRingRadius = 56.0f;

	// 撃った瞬間に照準を広げる割合と、元の大きさへ戻るまでの秒数。
	float pulseScale = 0.3f;
	float pulseSeconds = 0.08f;

	// 残りの弾のバーの、満タンのときの長さと太さ。
	float ammoBarLength = 46.0f;
	float ammoBarWidth = 4.0f;

	// 輪の右から、残りの弾のバーまでの距離。
	float ammoBarGap = 9.0f;

private:
	// 照準の画像の幅のうち、目盛りの外側までが占める割合。
	static constexpr float kAimingRingImageRatio = 0.85f;
	static constexpr float kHipRingImageRatio = 0.9f;

	/// <summary>
	/// スプライトを出すか隠すかをまとめて決め、散らばりの照準は構えているかで片方だけ出す。
	/// </summary>
	void SetVisible(bool isVisible, bool isAiming);

	/// <summary>
	/// 世界の点が映る画面の位置を、ピクセルで求める。最小化中と、点がカメラより手前のときはfalseを返す。
	/// </summary>
	bool ProjectToScreen(const KujataEngine::Vector3& worldPoint, KujataEngine::Vector2* screenPoint) const;

	/// <summary>
	/// スプライトのpivotを、画面の点に合わせて置く。
	/// </summary>
	void PlaceSprite(KujataEngine::SpriteRenderer* sprite, const KujataEngine::Vector2& screenPoint, const KujataEngine::Vector2& pivot, const KujataEngine::Vector2& size, const KujataEngine::Vector4& color);

	PlayerController* player_;
	Weapon* weapon_;
	Recoil* recoil_;
	const KujataEngine::Camera* camera_;
	KujataEngine::IWindow* window_;
	KujataEngine::SpriteRenderer* centerDot_;
	KujataEngine::SpriteRenderer* aimingRing_;
	KujataEngine::SpriteRenderer* hipRing_;
	KujataEngine::SpriteRenderer* ammoBack_;
	KujataEngine::SpriteRenderer* ammoFill_;
};
