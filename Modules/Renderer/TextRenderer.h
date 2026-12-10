#pragma once

#include "Core/Math/Vector2.h"
#include "Core/Math/Vector4.h"
#include "Interface/FontData.h"
#include "Interface/IRenderable.h"
#include "SceneGraph/Component.h"

#include <string>

namespace KujataEngine {

/// <summary>
/// 画面に文字を書くコンポーネント。1文字ずつ、文字の画像の一部をuvTransformで切り出してスプライトで描く。
/// 位置の単位は画面のピクセルで、原点は左上、Yは下向き。\nで改行する。表にない文字は描かずに飛ばす。
/// </summary>
class TextRenderer : public Component, public IRenderable {
public:
	/// <summary>
	/// fontDataは描いている間ずっと読むので、IAssetLibrary::GetFontDataの参照を渡す。
	/// </summary>
	explicit TextRenderer(const FontData& fontData);

	void SubmitRender(IRenderQueue* renderQueue) override;

	/// <summary>
	/// いちばん長い行の幅を返し、単位は画面のピクセル。
	/// </summary>
	float MeasureWidth() const;

	// UTF-8の文字列。
	std::string text;

	// 画面のどこを基準にするかで、0から1の割合。左上が(0,0)、右下が(1,1)。
	Vector2 anchor = {0.0f, 0.0f};

	// 文字の塊の中の、positionに合わせる点で、0から1の割合。
	Vector2 pivot = {0.0f, 0.0f};

	// 基準からpivotまでのずれ。
	Vector2 position = {0.0f, 0.0f};

	// 描く文字の大きさで、単位はピクセル。
	float fontSize = 32.0f;

	// 文字の画像に掛ける色で、白い文字はこの色になる。
	Vector4 color = {1.0f, 1.0f, 1.0f, 1.0f};

	// 描く順で、大きいほど手前になる。
	int sortingOrder = 0;

private:
	const FontData* fontData_ = nullptr;
};

} // namespace KujataEngine
