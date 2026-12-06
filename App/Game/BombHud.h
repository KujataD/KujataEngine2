#pragma once

#include "Core/Math/Vector2.h"
#include "Core/Math/Vector4.h"
#include "SceneGraph/Component.h"

namespace KujataEngine {
class SpriteRenderer;
}

class BombObjective;

/// <summary>
/// 画面の上の中央に、爆弾を置いている間は置く進みを、置いた後は起爆までの残りを横長のバーで出す。それ以外は隠す。
/// </summary>
class BombHud : public KujataEngine::Component {
public:
	/// <summary>
	/// 渡すスプライトは、それぞれ別のGameObjectに付いていて、backが背景、fillが中身。
	/// </summary>
	BombHud(const BombObjective* objective, KujataEngine::SpriteRenderer* back, KujataEngine::SpriteRenderer* fill);

	void Start() override;
	void Update() override;

	// バーが満タンのときの大きさと、画面の上の端から出す距離で、単位はピクセル。
	KujataEngine::Vector2 barSize = {320.0f, 16.0f};
	float marginTop = 32.0f;

	// 置いている間と、起爆を待つ間の中身の色。
	KujataEngine::Vector4 plantColor = {1.0f, 0.85f, 0.2f, 1.0f};
	KujataEngine::Vector4 fuseColor = {1.0f, 0.25f, 0.2f, 1.0f};
	KujataEngine::Vector4 backColor = {0.1f, 0.1f, 0.1f, 0.7f};

private:
	const BombObjective* objective_;
	KujataEngine::SpriteRenderer* back_;
	KujataEngine::SpriteRenderer* fill_;
};
