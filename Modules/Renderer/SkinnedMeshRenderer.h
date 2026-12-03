#pragma once

#include "Core/Math/Matrix4x4.h"
#include "Core/Math/Vector4.h"
#include "Interface/AssetHandle.h"
#include "Interface/IRenderable.h"
#include "SceneGraph/Component.h"

#include <vector>

namespace KujataEngine {

/// <summary>
/// 付いているGameObjectの位置に、骨で動かすメッシュを描くコンポーネント。骨の行列は、Animatorなどが毎フレーム渡す。
/// </summary>
class SkinnedMeshRenderer : public Component, public IRenderable {
public:
	/// <summary>
	/// meshは、頂点ごとの骨と重みを持つメッシュ。
	/// </summary>
	SkinnedMeshRenderer(MeshHandle mesh, TextureHandle texture);

	void SubmitRender(IRenderQueue* renderQueue) override;

	/// <summary>
	/// 頂点を読み込んだときの位置から今の位置へ運ぶ行列を、骨の番号の順に渡す。渡すまでは、読み込んだときの姿勢で描く。
	/// </summary>
	void SetSkinMatrices(const std::vector<Matrix4x4>& skinMatrices);

	// 画像の色に掛ける色。
	Vector4 tint = {1.0f, 1.0f, 1.0f, 1.0f};

	// trueなら光の計算をせず、画像の色にtintを掛けた色をそのまま出す。
	bool isUnlit = false;

private:
	MeshHandle mesh_;
	TextureHandle texture_;
	std::vector<Matrix4x4> skinMatrices_;
};

} // namespace KujataEngine
