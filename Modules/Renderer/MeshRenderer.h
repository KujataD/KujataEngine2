#pragma once

#include "Core/Math/Vector4.h"
#include "SceneGraph/Component.h"
#include "Interface/AssetHandle.h"
#include "Interface/IRenderable.h"

namespace KujataEngine {

/// <summary>
/// 付いているGameObjectの位置にメッシュを描くコンポーネント。
/// </summary>
class MeshRenderer : public Component, public IRenderable {
public:
	MeshRenderer(MeshHandle mesh, TextureHandle texture);

	void SubmitRender(IRenderQueue* renderQueue) override;

	// 画像の色に掛ける色。
	Vector4 tint = {1.0f, 1.0f, 1.0f, 1.0f};

	// trueなら光の計算をせず、画像の色にtintを掛けた色をそのまま出す。
	bool isUnlit = false;

private:
	MeshHandle mesh_;
	TextureHandle texture_;
};

} // namespace KujataEngine
