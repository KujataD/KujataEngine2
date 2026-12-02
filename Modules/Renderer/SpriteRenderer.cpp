#include "SpriteRenderer.h"

#include "Interface/IRenderQueue.h"
#include "SpriteLayout.h"

namespace KujataEngine {

SpriteRenderer::SpriteRenderer(TextureHandle texture) {
	texture_ = texture;
}

void SpriteRenderer::SubmitRender(IRenderQueue* renderQueue) {
	SpriteData sprite;
	sprite.texture = texture_;
	sprite.anchor = anchor;
	sprite.pivot = pivot;
	sprite.position = position;
	sprite.size = size;
	sprite.rotation = rotation;
	sprite.color = color;
	sprite.uvTransform = MakeSpriteUVTransform(uvOffset, uvScale, uvRotation);
	sprite.sortingOrder = sortingOrder;
	renderQueue->SubmitSprite(sprite);
}

} // namespace KujataEngine
