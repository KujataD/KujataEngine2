#include "EffectPass.h"

#include "Core/Assert.h"
#include "GraphicsKit/RootSignature.h"
#include "GraphicsKit/UploadBuffer.h"

#include <cstdio>
#include <cstring>

using Microsoft::WRL::ComPtr;

namespace KujataEngine {

// Effect.VS.hlslのEffectConstantsと並びを合わせる。
struct EffectConstants {
	Matrix4x4 view;
	Matrix4x4 projection;
};
static_assert(sizeof(EffectSprite) == 48, "EffectSpriteの大きさが変わったらEffect.VS.hlslも直す。");

// 粒1つを、三角形2つ分の6頂点で描く。
static const UINT kVerticesPerSprite = 6;

void EffectPass::Initialize(IGpu* gpu, IRenderPasses* renderPasses, const std::filesystem::path& resourcesDirectory, const std::vector<EffectSprite>* sprites,
    const std::array<uint32_t, kEffectKindCount>* counts) {
	sprites_ = sprites;
	counts_ = counts;
	shaderResourceHeap_ = renderPasses->GetShaderResourceHeap();

	const std::filesystem::path shaderDirectory = resourcesDirectory / L"Shaders";
	ShaderCompiler* shaderCompiler = renderPasses->GetShaderCompiler();
	ComPtr<IDxcBlob> vertexShader = shaderCompiler->Compile((shaderDirectory / L"Effect.VS.hlsl").wstring(), L"vs_6_0");
	ComPtr<IDxcBlob> pixelShader = shaderCompiler->Compile((shaderDirectory / L"Effect.PS.hlsl").wstring(), L"ps_6_0");

	// シェーダーの書き間違いや棚の不足は、止めずに演出を描かないだけにする。
	if (vertexShader == nullptr || pixelShader == nullptr || shaderResourceHeap_->GetFreeSlotCount() < 1 + kEffectKindCount) {
		printf("演出の描画を準備できなかったので、演出を描きません。\n");
		return;
	}

	ID3D12Device* device = gpu->GetDevice();
	CreateRootSignature(device);
	CreatePipelineState(gpu, vertexShader.Get(), pixelShader.Get());

	buffer_ = CreateUploadBuffer(device, sizeof(EffectSprite) * kMaxEffectSpriteCount);
	const HRESULT result = buffer_->Map(0, nullptr, reinterpret_cast<void**>(&mappedSprites_));
	KUJATA_ASSERT(SUCCEEDED(result));

	// Effect.VS.hlslのStructuredBuffer<EffectSprite>として読むための名札を、棚に置く。
	D3D12_SHADER_RESOURCE_VIEW_DESC viewDescription = {};
	viewDescription.Format = DXGI_FORMAT_UNKNOWN;
	viewDescription.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	viewDescription.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
	viewDescription.Buffer.NumElements = kMaxEffectSpriteCount;
	viewDescription.Buffer.StructureByteStride = sizeof(EffectSprite);

	const UINT heapIndex = shaderResourceHeap_->Allocate();
	device->CreateShaderResourceView(buffer_.Get(), &viewDescription, shaderResourceHeap_->GetCpuHandle(heapIndex));
	gpuHandle_ = shaderResourceHeap_->GetGpuHandle(heapIndex);

	constantBuffer_.Initialize(device, sizeof(EffectConstants), 1);
	isReady_ = true;
}

void EffectPass::LoadImages(IGpu* gpu, const std::array<const ImageData*, kEffectKindCount>& images) {
	if (!isReady_ || hasImages_) {
		return;
	}
	for (uint32_t i = 0; i < kEffectKindCount; i++) {
		images_[i].Initialize(gpu->GetDevice(), shaderResourceHeap_, *images[i]);
	}
	gpu->ExecuteImmediately([this, &images](ID3D12GraphicsCommandList* list) {
		for (uint32_t i = 0; i < kEffectKindCount; i++) {
			images_[i].RecordUpload(list, *images[i]);
		}
	});
	for (Texture& image : images_) {
		image.ReleaseUploadBuffer();
	}
	hasImages_ = true;
}

void EffectPass::Execute(const RenderContext& context) {
	if (!hasImages_ || sprites_->empty()) {
		return;
	}

	// Gpuが毎フレーム完了を待つので、前のフレームの粒を上書きしてもGPUはもう読んでいない。
	const UINT count = static_cast<UINT>(sprites_->size());
	std::memcpy(mappedSprites_, sprites_->data(), sizeof(EffectSprite) * count);

	const EffectConstants constants = { context.view, context.projection };
	constantBuffer_.Write(0, &constants);

	ID3D12GraphicsCommandList* list = context.commandList;
	const D3D12_VIEWPORT viewport = { 0.0f, 0.0f, context.targetWidth, context.targetHeight, 0.0f, 1.0f };
	const D3D12_RECT scissor = { 0, 0, static_cast<LONG>(context.targetWidth), static_cast<LONG>(context.targetHeight) };
	list->RSSetViewports(1, &viewport);
	list->RSSetScissorRects(1, &scissor);

	list->SetGraphicsRootSignature(rootSignature_.Get());
	list->SetPipelineState(pipelineState_.Get());
	shaderResourceHeap_->Bind(list);
	constantBuffer_.Bind(list, kConstantsRootParameterIndex, 0);
	list->SetGraphicsRootDescriptorTable(kSpritesRootParameterIndex, gpuHandle_);

	// 頂点の入力は使わず、頂点シェーダーが頂点の番号から何個目の粒のどの角かを求める。
	list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	UINT first = 0;
	for (uint32_t kind = 0; kind < kEffectKindCount; kind++) {
		const UINT kindCount = (*counts_)[kind];
		if (kindCount == 0) {
			continue;
		}
		images_[kind].Bind(list, kImageRootParameterIndex);
		list->SetGraphicsRoot32BitConstant(kFirstSpriteRootParameterIndex, first, 0);
		list->DrawInstanced(kindCount * kVerticesPerSprite, 1, 0, 0);
		first += kindCount;
	}
}

void EffectPass::CreateRootSignature(ID3D12Device* device) {
	const D3D12_DESCRIPTOR_RANGE spritesRange = MakeSingleRange(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 0);

	const D3D12_DESCRIPTOR_RANGE imageRange = MakeSingleRange(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1);
	const D3D12_STATIC_SAMPLER_DESC sampler = MakeWrapLinearSampler(0, D3D12_SHADER_VISIBILITY_PIXEL);

	D3D12_ROOT_PARAMETER rootParameters[4] = {};
	rootParameters[kConstantsRootParameterIndex] = MakeConstantsParameter(0, D3D12_SHADER_VISIBILITY_VERTEX);
	rootParameters[kSpritesRootParameterIndex] = MakeTableParameter(&spritesRange, D3D12_SHADER_VISIBILITY_VERTEX);

	rootParameters[kImageRootParameterIndex] = MakeTableParameter(&imageRange, D3D12_SHADER_VISIBILITY_PIXEL);
	D3D12_ROOT_PARAMETER& firstSprite = rootParameters[kFirstSpriteRootParameterIndex];
	firstSprite.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
	firstSprite.Constants.ShaderRegister = 1;
	firstSprite.Constants.Num32BitValues = 1;
	firstSprite.ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;

	D3D12_ROOT_SIGNATURE_DESC description = {};
	description.NumStaticSamplers = 1;
	description.pStaticSamplers = &sampler;
	description.NumParameters = _countof(rootParameters);
	description.pParameters = rootParameters;
	rootSignature_ = CreateRootSignatureFromDescription(device, description);
}

void EffectPass::CreatePipelineState(IGpu* gpu, IDxcBlob* vertexShader, IDxcBlob* pixelShader) {
	D3D12_GRAPHICS_PIPELINE_STATE_DESC description = {};
	description.pRootSignature = rootSignature_.Get();
	description.VS = { vertexShader->GetBufferPointer(), vertexShader->GetBufferSize() };
	description.PS = { pixelShader->GetBufferPointer(), pixelShader->GetBufferSize() };
	description.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;

	// 色は濃さを掛け済みなので、そのまま足し、アルファの分だけ下を隠す。1つの設定で光と煙の両方を描ける。
	D3D12_RENDER_TARGET_BLEND_DESC& blend = description.BlendState.RenderTarget[0];
	blend.BlendEnable = TRUE;
	blend.SrcBlend = D3D12_BLEND_ONE;
	blend.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
	blend.BlendOp = D3D12_BLEND_OP_ADD;
	blend.SrcBlendAlpha = D3D12_BLEND_ZERO;
	blend.DestBlendAlpha = D3D12_BLEND_ONE;
	blend.BlendOpAlpha = D3D12_BLEND_OP_ADD;
	blend.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
	description.SampleMask = UINT32_MAX;

	description.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
	description.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
	description.RasterizerState.DepthClipEnable = TRUE;
	description.NumRenderTargets = 1;
	description.RTVFormats[0] = gpu->GetRenderTargetFormat();

	description.DepthStencilState.DepthEnable = TRUE;
	description.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
	description.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
	description.DSVFormat = gpu->GetDepthFormat();
	description.SampleDesc.Count = 1;

	const HRESULT result = gpu->GetDevice()->CreateGraphicsPipelineState(&description, IID_PPV_ARGS(&pipelineState_));
	KUJATA_ASSERT(SUCCEEDED(result));
}

} // namespace KujataEngine
