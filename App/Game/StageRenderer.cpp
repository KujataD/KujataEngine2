#include "StageRenderer.h"

#include "Interface/IRenderQueue.h"

using namespace KujataEngine;

void StageRenderer::Add(const ModelHandles& model, const Matrix4x4& world) {
	pieces_.push_back({model, world});
}

void StageRenderer::SubmitRender(IRenderQueue* renderQueue) {
	for (const Piece& piece : pieces_) {
		renderQueue->Submit(piece.model.mesh, piece.model.texture, piece.world, {1.0f, 1.0f, 1.0f, 1.0f}, false);
	}
}
