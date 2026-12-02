#pragma once

#include "Core/Math/Vector2.h"
#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "Interface/ITime.h"
#include "Interface/IWindow.h"
#include "PlayerController.h"
#include "Recoil.h"
#include "Renderer/Camera.h"
#include "Renderer/SpriteRenderer.h"
#include "SceneGraph/Component.h"
#include "Weapon.h"

#include <array>

/// <summary>
/// 弾が散らばる円の縁に短い線を並べた照準を、反動でずれた狙いの先が映る画面の位置に貼り、横に残りの弾のバーを置く。
/// 線はふだん上下左右の4本で、弾が当たったときだけ斜めの4本を一瞬出す。大きさと距離の単位は画面のピクセル。
/// </summary>
class CrosshairHud : public KujataEngine::Component {
public:
	// 円の縁に並べる線の数で、偶数番目がいつも出す上下左右、奇数番目が当たったときに出す斜め。
	static constexpr int kTickCount = 8;

	/// <summary>
	/// 渡すスプライトは、それぞれ別のGameObjectに付いていて、このコンポーネントが毎フレーム動かす。ticksは上から時計回りに並べる。
	/// </summary>
	CrosshairHud(PlayerController* player, Weapon* weapon, Recoil* recoil, const KujataEngine::Camera* camera, KujataEngine::IWindow* window, KujataEngine::ITime* time, const std::array<KujataEngine::SpriteRenderer*, kTickCount>& ticks, KujataEngine::SpriteRenderer* centerDot, KujataEngine::SpriteRenderer* ammoBack, KujataEngine::SpriteRenderer* ammoFill);

	void Update() override;

	// 照準の色。
	KujataEngine::Vector4 normalColor = {1.0f, 1.0f, 1.0f, 0.9f};

	// 構えている間の照準の色。
	//KujataEngine::Vector4 aimingColor = {1.0f, 0.7f, 0.25f, 1.0f};
	KujataEngine::Vector4 aimingColor = normalColor;

	// リロード中と、走って撃てないときの色。
	KujataEngine::Vector4 blockedColor = {1.0f, 0.3f, 0.25f, 0.9f};

	// 残りの弾のバーの、撃って空いた所の色。
	KujataEngine::Vector4 ammoEmptyColor = {0.1f, 0.1f, 0.1f, 0.7f};

	// 縁に並べる線の長さと太さ。
	float tickLength = 12.0f;
	float tickWidth = 5.0f;

	// 円が小さくなりすぎて線が重ならないようにする、半径の下限。
	float minRingRadius = 6.0f;

	// 弾が当たったときに出す斜めの線の長さと、消えるまでの秒数。
	float hitTickLength = 12.0f;
	float hitMarkerSeconds = 0.25f;

	// 構えている間に出す、中心の点の大きさ。
	float centerDotSize = 3.0f;

	// 残りの弾のバーの、満タンのときの長さと太さ。
	float ammoBarLength = 46.0f;
	float ammoBarWidth = 4.0f;

	// 線の外側から、残りの弾のバーまでの距離。
	float ammoBarGap = 6.0f;

private:
	/// <summary>
	/// スプライトを出すか隠すかをまとめて決める。
	/// </summary>
	void SetVisible(bool isVisible);

	/// <summary>
	/// 世界の点が映る画面の位置を、ピクセルで求める。最小化中と、点がカメラより手前のときはfalseを返す。
	/// </summary>
	bool ProjectToScreen(const KujataEngine::Vector3& worldPoint, KujataEngine::Vector2* screenPoint) const;

	/// <summary>
	/// 円の縁に線を並べ、斜めの線は当たってからの時間に応じて透かす。
	/// </summary>
	void PlaceTicks(const KujataEngine::Vector2& center, float ringRadius, const KujataEngine::Vector4& color);

	/// <summary>
	/// スプライトのpivotを、画面の点に合わせて置く。
	/// </summary>
	void PlaceSprite(KujataEngine::SpriteRenderer* sprite, const KujataEngine::Vector2& screenPoint, const KujataEngine::Vector2& pivot, const KujataEngine::Vector2& size, const KujataEngine::Vector4& color);

	PlayerController* player_;
	Weapon* weapon_;
	Recoil* recoil_;
	const KujataEngine::Camera* camera_;
	KujataEngine::IWindow* window_;
	KujataEngine::ITime* time_;
	std::array<KujataEngine::SpriteRenderer*, kTickCount> ticks_;
	KujataEngine::SpriteRenderer* centerDot_;
	KujataEngine::SpriteRenderer* ammoBack_;
	KujataEngine::SpriteRenderer* ammoFill_;

	// 前のフレームで見た、武器の弾が当たった数。
	int lastHitCount_ = 0;

	// 最後に弾が当たってからの秒数で、まだ当たっていなければ大きな値にしておく。
	float secondsSinceHit_ = 1000.0f;
};
