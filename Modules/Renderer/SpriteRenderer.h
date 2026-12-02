#pragma once

#include "Core/Math/Vector2.h"
#include "Core/Math/Vector4.h"
#include "Interface/AssetHandle.h"
#include "Interface/IRenderable.h"
#include "SceneGraph/Component.h"

namespace KujataEngine {

/// <summary>
/// 画面に画像を1枚貼るコンポーネント。GameObjectの位置は使わず、世界の物に隠れない。
/// 位置と大きさの単位は画面のピクセルで、原点は左上、Yは下向き。既定では、positionに画像の中心が来る。
/// </summary>
class SpriteRenderer : public Component, public IRenderable {
public:
	explicit SpriteRenderer(TextureHandle texture);

	void SubmitRender(IRenderQueue* renderQueue) override;

	// 画面のどこを基準にするかで、0から1の割合。左上が(0,0)、右下が(1,1)。
	Vector2 anchor = {0.0f, 0.0f};

	// 画像の中の、位置と回転の中心で、0から1の割合。
	Vector2 pivot = {0.5f, 0.5f};

	// 基準からpivotまでのずれ。
	Vector2 position = {0.0f, 0.0f};

	Vector2 size = {100.0f, 100.0f};

	// pivotまわりの回転で、単位はラジアン。正で時計回り。
	float rotation = 0.0f;

	// 画像の色に掛ける色で、アルファを下げると後ろが透ける。
	Vector4 color = {1.0f, 1.0f, 1.0f, 1.0f};

	// 描く順で、大きいほど手前になる。
	int sortingOrder = 0;

	// 画像のどこを使うかで、移動と拡大は画像全体を1とした割合。
	Vector2 uvOffset = {0.0f, 0.0f};
	Vector2 uvScale = {1.0f, 1.0f};

	// UVを回す角度で、単位はラジアン。
	float uvRotation = 0.0f;

private:
	TextureHandle texture_;
};

} // namespace KujataEngine
