#include "SkinnedMeshRenderer.h"

#include "Interface/IRenderQueue.h"
#include "SceneGraph/GameObject.h"

namespace KujataEngine {

SkinnedMeshRenderer::SkinnedMeshRenderer(MeshHandle mesh, TextureHandle texture) {
	mesh_ = mesh;
	texture_ = texture;
}

void SkinnedMeshRenderer::SubmitRender(IRenderQueue* renderQueue) {
	const Matrix4x4& world = GetOwner()->GetTransform().matWorld_;

	// 頂点は読み込んだときの姿勢で入っているので、行列がまだなければ、骨のない物としてそのまま描ける。
	if (skinMatrices_.empty()) {
		renderQueue->Submit(mesh_, texture_, world, tint, isUnlit);
		return;
	}
	renderQueue->SubmitSkinned(mesh_, texture_, world, tint, isUnlit, skinMatrices_.data(), static_cast<uint32_t>(skinMatrices_.size()));
}

void SkinnedMeshRenderer::SetSkinMatrices(const std::vector<Matrix4x4>& skinMatrices) {
	skinMatrices_ = skinMatrices;
}

} // namespace KujataEngine
