#include "VisionShadePass.h"

#include "Core/Assert.h"
#include "Core/Math/Matrix4x4.h"
#include "GraphicsKit/IRenderPasses.h"
#include "Interface/IAssetLibrary.h"

#include <algorithm>

using namespace KujataEngine;

namespace {

// VisionShade.PS.hlslのVisionShadeConstantsと並びを合わせる。
struct VisionShadeConstants {
	// 画面の点と深度から、世界の位置を戻す行列。
	Matrix4x4 clipToWorld;
	Vector3 origin;
	float darkness;
	float targetWidth;
	float targetHeight;
	float edgeSoftness;
	float padding;

	// HLSLの配列は1要素が16バイトになるので、4つずつ詰めて読む。
	float distances[kVisionRayCount];
};
static_assert(sizeof(VisionShadeConstants) == 96 + sizeof(float) * kVisionRayCount, "VisionShadeConstantsの大きさが変わったらVisionShade.PS.hlslも直す。");

} // namespace

std::vector<std::string> VisionShadePass::GetProvidedServices() {
	return {kVisionShadeServiceName};
}

std::vector<std::string> VisionShadePass::GetRequiredServices() {
	return {kRenderPassesServiceName, kGpuServiceName, kAssetLibraryServiceName};
}

void VisionShadePass::Startup(ServiceRegistry& services, FrameLoop&) {
	IRenderPasses* renderPasses = static_cast<IRenderPasses*>(services.Get(kRenderPassesServiceName));
	KUJATA_ASSERT(renderPasses != nullptr);

	gpu_ = static_cast<IGpu*>(services.Get(kGpuServiceName));
	KUJATA_ASSERT(gpu_ != nullptr);

	IAssetLibrary* assets = static_cast<IAssetLibrary*>(services.Get(kAssetLibraryServiceName));
	KUJATA_ASSERT(assets != nullptr);

	isReady_ = effect_.Initialize(gpu_, renderPasses, assets->GetEngineResourcesDirectory(), assets->GetDataDirectory() / L"Shaders" / L"VisionShade.PS.hlsl", sizeof(VisionShadeConstants), FullscreenBlend::Alpha);
	renderPasses->AddPass(this, RenderStage::Effect, 0);

	services.Register(kVisionShadeServiceName, this);
}

void VisionShadePass::SetShape(const VisionShape& shape) {
	shape_ = shape;
	hasShape_ = true;
}

void VisionShadePass::Execute(const RenderContext& context) {
	if (!isReady_ || !hasShape_) {
		return;
	}

	// 形が届かないフレームは暗くしないように、使ったら忘れる。
	hasShape_ = false;

	VisionShadeConstants constants = {};
	constants.clipToWorld = Inverse(context.viewProjection);
	constants.origin = shape_.origin;
	constants.darkness = darkness;
	constants.targetWidth = context.targetWidth;
	constants.targetHeight = context.targetHeight;
	constants.edgeSoftness = edgeSoftness;
	std::copy(shape_.distances.begin(), shape_.distances.end(), constants.distances);

	gpu_->CreateDepthShaderView(effect_.GetTextureDestination());
	gpu_->BeginDepthRead(context.commandList);
	effect_.Draw(context, &constants);
	gpu_->EndDepthRead(context.commandList);
}
