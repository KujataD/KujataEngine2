#pragma once

#include "Core/Math/Vector2.h"
#include "Core/Math/Vector4.h"
#include "SceneGraph/Component.h"

namespace KujataEngine {
class SpriteRenderer;
}

class Health;

/// <summary>
/// 画面の左下に自機のHPを横長のバーで見せ、減った分だけ右から縮める。
/// </summary>
class HealthHud : public KujataEngine::Component {
public:
	/// <summary>
	/// 渡すスプライトは、それぞれ別のGameObjectに付いていて、backが背景、fillがHPの分の中身。
	/// </summary>
	HealthHud(const Health* health, KujataEngine::SpriteRenderer* back, KujataEngine::SpriteRenderer* fill);

	void Start() override;
	void Update() override;

	// HPが満タンのときのバーの大きさで、単位はピクセル。
	KujataEngine::Vector2 barSize = {240.0f, 16.0f};

	// 画面の左下の角から、バーの左下までの距離。
	KujataEngine::Vector2 margin = {32.0f, 32.0f};

	// 中身の色で、明るさを残りの弾の色にそろえた赤。
	KujataEngine::Vector4 fillColor = {1.0f, 0.3f, 0.3f, 1.0f};

	// 背景の色。
	KujataEngine::Vector4 backColor = {0.1f, 0.1f, 0.1f, 0.7f};

private:
	const Health* health_;
	KujataEngine::SpriteRenderer* back_;
	KujataEngine::SpriteRenderer* fill_;
};
