#pragma once

#include "Core/Math/Vector2.h"
#include "Core/Math/Vector4.h"
#include "SceneGraph/Component.h"

#include <vector>

namespace KujataEngine {
class SpriteRenderer;
}

class Weapon;

/// <summary>
/// 画面の右下に弾の画像を縦に並べて残りの弾を見せ、撃つたびに上から順に消す。
/// </summary>
class AmmoHud : public KujataEngine::Component {
public:
	/// <summary>
	/// 渡すスプライトは、それぞれ別のGameObjectに付いていて、上から順に並べる。数は弾倉の大きさに合わせる。
	/// </summary>
	AmmoHud(const Weapon* weapon, const std::vector<KujataEngine::SpriteRenderer*>& bullets);

	void Start() override;
	void Update() override;

	// 弾の画像1つの大きさで、単位はピクセル。
	KujataEngine::Vector2 bulletSize = {40.0f, 18.0f};

	// 弾と弾の間の隙間。
	float bulletGap = 4.0f;

	// 画面の右下の角から、いちばん下の弾の右下までの距離。
	KujataEngine::Vector2 margin = {32.0f, 32.0f};

	// 弾の色。
	KujataEngine::Vector4 bulletColor = {1.0f, 0.65f, 0.3f, 1.0f};

private:
	const Weapon* weapon_;
	std::vector<KujataEngine::SpriteRenderer*> bullets_;
};
