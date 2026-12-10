#include "RenderQueue.h"

namespace KujataEngine {

void RenderQueue::SetCamera(const CameraData& camera) {
	camera_ = camera;
	hasCamera_ = true;
}

void RenderQueue::SetDirectionalLight(const DirectionalLightData& light) {
	directionalLight_ = light;
	hasDirectionalLight_ = true;
}

void RenderQueue::Submit(MeshHandle mesh, TextureHandle texture, const Matrix4x4& world, const Vector4& tint, bool isUnlit) {
	DrawRequest request;
	request.mesh = mesh;
	request.texture = texture;
	request.world = world;
	request.tint = tint;
	request.isUnlit = isUnlit;
	drawRequests_.push_back(request);
}

void RenderQueue::SubmitSkinned(MeshHandle mesh, TextureHandle texture, const Matrix4x4& world, const Vector4& tint, bool isUnlit, const Matrix4x4* skinMatrices, uint32_t boneCount) {
	SkinnedDrawRequest request;
	request.mesh = mesh;
	request.texture = texture;
	request.world = world;
	request.tint = tint;
	request.isUnlit = isUnlit;
	request.firstBone = static_cast<uint32_t>(skinMatrices_.size());
	request.boneCount = boneCount;
	skinnedDrawRequests_.push_back(request);
	skinMatrices_.insert(skinMatrices_.end(), skinMatrices, skinMatrices + boneCount);
}

void RenderQueue::SubmitSprite(const SpriteData& sprite) {
	sprites_.push_back(sprite);
}

bool RenderQueue::HasCamera() const { return hasCamera_; }

const CameraData& RenderQueue::GetCamera() const { return camera_; }

bool RenderQueue::HasDirectionalLight() const { return hasDirectionalLight_; }

const DirectionalLightData& RenderQueue::GetDirectionalLight() const { return directionalLight_; }

const std::vector<DrawRequest>& RenderQueue::GetDrawRequests() const { return drawRequests_; }

const std::vector<SkinnedDrawRequest>& RenderQueue::GetSkinnedDrawRequests() const { return skinnedDrawRequests_; }

const std::vector<Matrix4x4>& RenderQueue::GetSkinMatrices() const { return skinMatrices_; }

const std::vector<SpriteData>& RenderQueue::GetSprites() const { return sprites_; }

void RenderQueue::Clear() {
	hasCamera_ = false;
	hasDirectionalLight_ = false;
	drawRequests_.clear();
	skinnedDrawRequests_.clear();
	skinMatrices_.clear();
	sprites_.clear();
}

} // namespace KujataEngine
