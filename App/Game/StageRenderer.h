#pragma once

#include "Core/Math/Matrix4x4.h"
#include "Interface/AssetHandle.h"
#include "Interface/IRenderable.h"
#include "SceneGraph/Component.h"

#include <vector>

/// <summary>
/// 動かないモデルをまとめて描く部品。壁の見た目を1つずつGameObjectにすると、光線や衝突が調べる物が増えて重くなるので、ここに集める。
/// </summary>
class StageRenderer : public KujataEngine::Component, public KujataEngine::IRenderable {
public:
	/// <summary>
	/// 指定の行列の位置に描くモデルを1つ足す。
	/// </summary>
	void Add(const KujataEngine::ModelHandles& model, const KujataEngine::Matrix4x4& world);

	void SubmitRender(KujataEngine::IRenderQueue* renderQueue) override;

private:
	struct Piece {
		KujataEngine::ModelHandles model;
		KujataEngine::Matrix4x4 world;
	};

	std::vector<Piece> pieces_;
};
