#include "GraphicsKit/FullscreenEffect.h"

#include "Core/Assert.h"
#include "GraphicsKit/IRenderPasses.h"
#include "GraphicsKit/RootSignature.h"
#include "GraphicsKit/ShaderCompiler.h"
#include "GraphicsKit/ShaderResourceHeap.h"

#include <cstdio>

using Microsoft::WRL::ComPtr;

namespace KujataEngine {

// RootSignatureの中で、定数バッファとテクスチャの表が何番目の入口か。
static const UINT kConstantsRootParameterIndex = 0;
static const UINT kTextureRootParameterIndex = 1;

bool FullscreenEffect::Initialize(IGpu* gpu, IRenderPasses* renderPasses, const std::filesystem::path& engineResourcesDirectory, const std::filesystem::path& pixelShaderPath, UINT constantsSize, FullscreenBlend blend) {
	shaderResourceHeap_ = renderPasses->GetShaderResourceHeap();

	ShaderCompiler* shaderCompiler = renderPasses->GetShaderCompiler();
	ComPtr<IDxcBlob> vertexShader = shaderCompiler->Compile((engineResourcesDirectory / L"Shaders" / L"Fullscreen.VS.hlsl").wstring(), L"vs_6_0");
	ComPtr<IDxcBlob> pixelShader = shaderCompiler->Compile(pixelShaderPath.wstring(), L"ps_6_0");

	// シェーダーの書き間違いは普通に起きるので、止めずに描かないだけにする。
	if (vertexShader == nullptr || pixelShader == nullptr) {
		printf("画面効果のシェーダーを準備できなかったので、この効果を描きません。\n");
		return false;
	}
	if (!shaderResourceHeap_->HasFreeSlot()) {
		printf("棚に空きがないので、画面効果を描きません。\n");
		return false;
	}

	ID3D12Device* device = gpu->GetDevice();
	CreateRootSignature(device);
	CreatePipelineState(gpu, vertexShader->GetBufferPointer(), vertexShader->GetBufferSize(), pixelShader->GetBufferPointer(), pixelShader->GetBufferSize(), blend);
	constantBuffer_.Initialize(device, constantsSize, 1);
	textureIndex_ = shaderResourceHeap_->Allocate();
	isReady_ = true;
	return true;
}

D3D12_CPU_DESCRIPTOR_HANDLE FullscreenEffect::GetTextureDestination() {
	KUJATA_ASSERT(isReady_);
	return shaderResourceHeap_->GetCpuHandle(textureIndex_);
}

void FullscreenEffect::Draw(const RenderContext& context, const void* constants) {
	if (!isReady_) {
		return;
	}

	// Gpuが毎フレーム完了を待つので、前のフレームの定数を上書きしてもGPUはもう読んでいない。
	constantBuffer_.Write(0, constants);

	ID3D12GraphicsCommandList* list = context.commandList;
	const D3D12_VIEWPORT viewport = { 0.0f, 0.0f, context.targetWidth, context.targetHeight, 0.0f, 1.0f };
	const D3D12_RECT scissor = { 0, 0, static_cast<LONG>(context.targetWidth), static_cast<LONG>(context.targetHeight) };
	list->RSSetViewports(1, &viewport);
	list->RSSetScissorRects(1, &scissor);

	list->SetGraphicsRootSignature(rootSignature_.Get());
	list->SetPipelineState(pipelineState_.Get());
	shaderResourceHeap_->Bind(list);
	constantBuffer_.Bind(list, kConstantsRootParameterIndex, 0);
	list->SetGraphicsRootDescriptorTable(kTextureRootParameterIndex, shaderResourceHeap_->GetGpuHandle(textureIndex_));

	// 頂点の入力は使わず、頂点シェーダーが番号から画面を覆う三角形を作る。
	list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	list->DrawInstanced(3, 1, 0, 0);
}

void FullscreenEffect::CreateRootSignature(ID3D12Device* device) {
	const D3D12_DESCRIPTOR_RANGE textureRange = MakeSingleRange(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 0);

	D3D12_ROOT_PARAMETER rootParameters[2] = {};
	rootParameters[kConstantsRootParameterIndex] = MakeConstantsParameter(0, D3D12_SHADER_VISIBILITY_PIXEL);
	rootParameters[kTextureRootParameterIndex] = MakeTableParameter(&textureRange, D3D12_SHADER_VISIBILITY_PIXEL);

	// s0は、画像を読む効果のためのサンプラー。
	const D3D12_STATIC_SAMPLER_DESC sampler = MakeWrapLinearSampler(0, D3D12_SHADER_VISIBILITY_PIXEL);

	D3D12_ROOT_SIGNATURE_DESC description = {};
	description.NumParameters = _countof(rootParameters);
	description.pParameters = rootParameters;
	description.NumStaticSamplers = 1;
	description.pStaticSamplers = &sampler;
	rootSignature_ = CreateRootSignatureFromDescription(device, description);
}

void FullscreenEffect::CreatePipelineState(IGpu* gpu, const void* vertexShader, size_t vertexShaderSize, const void* pixelShader, size_t pixelShaderSize, FullscreenBlend blend) {
	D3D12_GRAPHICS_PIPELINE_STATE_DESC description = {};
	description.pRootSignature = rootSignature_.Get();
	description.VS = { vertexShader, vertexShaderSize };
	description.PS = { pixelShader, pixelShaderSize };
	description.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;

	// 画面のアルファは変えない。
	D3D12_RENDER_TARGET_BLEND_DESC& blendState = description.BlendState.RenderTarget[0];
	blendState.BlendEnable = TRUE;
	blendState.SrcBlend = D3D12_BLEND_SRC_ALPHA;
	blendState.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
	blendState.BlendOp = D3D12_BLEND_OP_ADD;
	blendState.SrcBlendAlpha = D3D12_BLEND_ZERO;
	blendState.DestBlendAlpha = D3D12_BLEND_ONE;
	blendState.BlendOpAlpha = D3D12_BLEND_OP_ADD;
	blendState.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
	if (blend == FullscreenBlend::Multiply) {
		blendState.SrcBlend = D3D12_BLEND_DEST_COLOR;
		blendState.DestBlend = D3D12_BLEND_ZERO;
	}
	description.SampleMask = UINT32_MAX;

	description.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
	description.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
	description.RasterizerState.DepthClipEnable = TRUE;

	// 深度は描き先につながないので、深度テストをせず、形式も指定しない。
	description.NumRenderTargets = 1;
	description.RTVFormats[0] = gpu->GetRenderTargetFormat();
	description.SampleDesc.Count = 1;

	const HRESULT result = gpu->GetDevice()->CreateGraphicsPipelineState(&description, IID_PPV_ARGS(&pipelineState_));
	KUJATA_ASSERT(SUCCEEDED(result));
}

} // namespace KujataEngine
