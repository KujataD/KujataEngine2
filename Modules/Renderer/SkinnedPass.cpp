#include "SkinnedPass.h"

#include "Core/Assert.h"
#include "GraphicsKit/RootSignature.h"
#include "GraphicsKit/UploadBuffer.h"
#include "Interface/AssetData.h"
#include "ObjectLighting.h"

#include <cstddef>
#include <cstdio>
#include <cstring>

using Microsoft::WRL::ComPtr;

namespace KujataEngine {

// Skinned3D.VS.hlslのTransformDataと並びを合わせ、HLSLの16バイトの区切りに合うように詰め物を入れる。
struct SkinnedTransformData {
	Matrix4x4 worldViewProjection;
	Matrix4x4 worldInverseTranspose;
	Vector4 tint;

	// 光の計算をしないなら1、するなら0。
	float unlit;

	// このメッシュの骨の行列が、骨の行列の一覧の何番目から並んでいるか。
	uint32_t firstBone;
	float padding[2];
};
static_assert(sizeof(SkinnedTransformData) == 160, "SkinnedTransformDataの大きさが変わったらSkinned3D.VS.hlslも直す。");
static_assert(sizeof(VertexSkin) == 32, "VertexSkinの大きさが変わったら入力の設定とSkinned3D.VS.hlslも直す。");

// 1フレームに描ける、骨で動かす物の数。
static const UINT kMaxDrawCount = 256;

// 1フレームに使える骨の行列の数で、描く物の骨を全部合わせた数。
static const UINT kMaxBoneCount = 8192;

void SkinnedPass::Initialize(IGpu* gpu, IRenderPasses* renderPasses, const std::filesystem::path& resourcesDirectory, const RenderQueue* renderQueue, GpuAssetTable* gpuAssets) {
	shaderResourceHeap_ = renderPasses->GetShaderResourceHeap();
	renderQueue_ = renderQueue;
	gpuAssets_ = gpuAssets;

	// 頂点を運ぶ所だけが違うので、ピクセルシェーダーは骨のない物と同じ物を使う。
	const std::filesystem::path shaderDirectory = resourcesDirectory / L"Shaders";
	ShaderCompiler* shaderCompiler = renderPasses->GetShaderCompiler();
	ComPtr<IDxcBlob> vertexShader = shaderCompiler->Compile((shaderDirectory / L"Skinned3D.VS.hlsl").wstring(), L"vs_6_0");
	ComPtr<IDxcBlob> pixelShader = shaderCompiler->Compile((shaderDirectory / L"Object3D.PS.hlsl").wstring(), L"ps_6_0");

	// シェーダーの書き間違いは普通に起きるので、止めずに描かないだけにする。
	if (vertexShader == nullptr || pixelShader == nullptr) {
		printf("シェーダーを準備できなかったので、骨で動かす物を描きません。\n");
		return;
	}

	// 棚は満杯になると増やせないので、止めずに描かないだけにする。
	if (!shaderResourceHeap_->HasFreeSlot()) {
		printf("棚に空きがないので、骨で動かす物を描きません。\n");
		return;
	}

	ID3D12Device* device = gpu->GetDevice();
	CreateRootSignature(device);
	CreatePipelineState(gpu, vertexShader.Get(), pixelShader.Get());
	CreateBoneBuffer(device);
	transformBuffer_.Initialize(device, sizeof(SkinnedTransformData), kMaxDrawCount);
	lightBuffer_.Initialize(device, sizeof(LightData), 1);
	isReady_ = true;
}

void SkinnedPass::Execute(const RenderContext& context) {
	if (!isReady_) {
		return;
	}

	const std::vector<SkinnedDrawRequest>& drawRequests = renderQueue_->GetSkinnedDrawRequests();
	if (drawRequests.empty()) {
		return;
	}

	// Gpuが毎フレーム完了を待つので、前のフレームの行列を上書きしてもGPUはもう読んでいない。
	const std::vector<Matrix4x4>& skinMatrices = renderQueue_->GetSkinMatrices();
	const size_t boneCount = (std::min)(skinMatrices.size(), static_cast<size_t>(kMaxBoneCount));
	std::memcpy(bones_, skinMatrices.data(), sizeof(Matrix4x4) * boneCount);

	ID3D12GraphicsCommandList* list = context.commandList;

	// 工程ごとに独立させるため、前の工程と同じ範囲をここでも設定する。
	const D3D12_VIEWPORT viewport = {0.0f, 0.0f, context.targetWidth, context.targetHeight, 0.0f, 1.0f};
	const D3D12_RECT scissor = {0, 0, static_cast<LONG>(context.targetWidth), static_cast<LONG>(context.targetHeight)};
	list->RSSetViewports(1, &viewport);
	list->RSSetScissorRects(1, &scissor);

	list->SetPipelineState(pipelineState_.Get());
	list->SetGraphicsRootSignature(rootSignature_.Get());
	shaderResourceHeap_->Bind(list);
	list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	list->SetGraphicsRootDescriptorTable(kBonesRootParameterIndex, bonesGpuHandle_);

	const LightData lightData = MakeLightData(*renderQueue_);
	lightBuffer_.Write(0, &lightData);
	lightBuffer_.Bind(list, kLightRootParameterIndex, 0);

	// 物の数はゲームしだいで増えるので、止めずに上限までだけを描く。
	if (drawRequests.size() > kMaxDrawCount && !hasWarnedTooManyDraws_) {
		printf("骨で動かす物が%u個を超えたので、超えた分は描きません。\n", kMaxDrawCount);
		hasWarnedTooManyDraws_ = true;
	}

	for (UINT drawIndex = 0; drawIndex < drawRequests.size() && drawIndex < kMaxDrawCount; drawIndex++) {
		const SkinnedDrawRequest& request = drawRequests[drawIndex];

		// 行列がバッファに入りきらなかった物は、範囲の外を読まないように描かない。
		if (request.firstBone + request.boneCount > boneCount) {
			if (!hasWarnedTooManyBones_) {
				printf("骨の行列が%u個を超えたので、超えた分の物は描きません。\n", kMaxBoneCount);
				hasWarnedTooManyBones_ = true;
			}
			continue;
		}

		// 重みのないメッシュを頼まれても、2本目の頂点がないので描けない。
		GpuMesh& mesh = gpuAssets_->GetMesh(request.mesh);
		if (!mesh.hasSkin) {
			continue;
		}

		SkinnedTransformData transformData = {};
		transformData.worldViewProjection = request.world * context.viewProjection;
		transformData.worldInverseTranspose = Transpose(Inverse(request.world));
		transformData.tint = request.tint;
		transformData.unlit = request.isUnlit ? 1.0f : 0.0f;
		transformData.firstBone = request.firstBone;
		transformBuffer_.Write(drawIndex, &transformData);
		transformBuffer_.Bind(list, kTransformRootParameterIndex, drawIndex);

		mesh.vertexBuffer.Bind(list, 0);
		mesh.skinBuffer.Bind(list, 1);
		mesh.indexBuffer.Bind(list);
		gpuAssets_->GetTexture(request.texture).Bind(list, kTextureRootParameterIndex);

		list->DrawIndexedInstanced(mesh.indexBuffer.GetIndexCount(), 1, 0, 0, 0);
	}
}

void SkinnedPass::CreateRootSignature(ID3D12Device* device) {
	const D3D12_DESCRIPTOR_RANGE textureRange = MakeSingleRange(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 0);
	const D3D12_DESCRIPTOR_RANGE bonesRange = MakeSingleRange(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 0);

	D3D12_ROOT_PARAMETER rootParameters[4] = {};

	// 頂点シェーダーのb0で行列を、t0で骨の行列を、ピクセルシェーダーのt0でテクスチャを、b1で光を受け取る。
	// どちらもt0だが、見せるシェーダーが違うので重ならない。
	rootParameters[kTransformRootParameterIndex] = MakeConstantsParameter(0, D3D12_SHADER_VISIBILITY_VERTEX);
	rootParameters[kTextureRootParameterIndex] = MakeTableParameter(&textureRange, D3D12_SHADER_VISIBILITY_PIXEL);
	rootParameters[kLightRootParameterIndex] = MakeConstantsParameter(1, D3D12_SHADER_VISIBILITY_PIXEL);
	rootParameters[kBonesRootParameterIndex] = MakeTableParameter(&bonesRange, D3D12_SHADER_VISIBILITY_VERTEX);

	// s0はミップの間も補間するトライリニアで読み、0から1の外は繰り返す。
	const D3D12_STATIC_SAMPLER_DESC sampler = MakeWrapLinearSampler(0, D3D12_SHADER_VISIBILITY_PIXEL);

	D3D12_ROOT_SIGNATURE_DESC description = {};
	description.NumParameters = _countof(rootParameters);
	description.pParameters = rootParameters;
	description.NumStaticSamplers = 1;
	description.pStaticSamplers = &sampler;
	description.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
	rootSignature_ = CreateRootSignatureFromDescription(device, description);
}

void SkinnedPass::CreatePipelineState(IGpu* gpu, IDxcBlob* vertexShader, IDxcBlob* pixelShader) {
	// 1本目の頂点はMeshVertex、2本目はVertexSkinで、Skinned3D.VS.hlslのVertexInputと並びを合わせる。
	static_assert(sizeof(MeshVertex) == 32, "MeshVertexの大きさが変わったら入力の設定も直す。");

	D3D12_INPUT_ELEMENT_DESC inputElements[5] = {};
	inputElements[0].SemanticName = "POSITION";
	inputElements[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	inputElements[0].InputSlot = 0;
	inputElements[0].AlignedByteOffset = offsetof(MeshVertex, position);
	inputElements[0].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
	inputElements[1].SemanticName = "TEXCOORD";
	inputElements[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	inputElements[1].InputSlot = 0;
	inputElements[1].AlignedByteOffset = offsetof(MeshVertex, uv);
	inputElements[1].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
	inputElements[2].SemanticName = "NORMAL";
	inputElements[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	inputElements[2].InputSlot = 0;
	inputElements[2].AlignedByteOffset = offsetof(MeshVertex, normal);
	inputElements[2].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
	inputElements[3].SemanticName = "BLENDINDICES";
	inputElements[3].Format = DXGI_FORMAT_R32G32B32A32_UINT;
	inputElements[3].InputSlot = 1;
	inputElements[3].AlignedByteOffset = offsetof(VertexSkin, boneIndices);
	inputElements[3].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
	inputElements[4].SemanticName = "BLENDWEIGHT";
	inputElements[4].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	inputElements[4].InputSlot = 1;
	inputElements[4].AlignedByteOffset = offsetof(VertexSkin, weights);
	inputElements[4].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;

	D3D12_GRAPHICS_PIPELINE_STATE_DESC description = {};
	description.pRootSignature = rootSignature_.Get();
	description.VS = {vertexShader->GetBufferPointer(), vertexShader->GetBufferSize()};
	description.PS = {pixelShader->GetBufferPointer(), pixelShader->GetBufferSize()};
	description.InputLayout = {inputElements, _countof(inputElements)};
	description.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
	description.SampleMask = UINT32_MAX;
	description.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
	description.RasterizerState.CullMode = D3D12_CULL_MODE_BACK;
	description.RasterizerState.DepthClipEnable = TRUE;
	description.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	description.NumRenderTargets = 1;
	description.RTVFormats[0] = gpu->GetRenderTargetFormat();
	description.DepthStencilState.DepthEnable = TRUE;
	description.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
	description.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
	description.DSVFormat = gpu->GetDepthFormat();
	description.SampleDesc.Count = 1;

	const HRESULT result = gpu->GetDevice()->CreateGraphicsPipelineState(&description, IID_PPV_ARGS(&pipelineState_));
	KUJATA_ASSERT(SUCCEEDED(result));
}

void SkinnedPass::CreateBoneBuffer(ID3D12Device* device) {
	// 毎フレーム書き込むので、CPUから書けるバッファを開いたままにする。同じバッファを上書きするので、名札は1回作ればよい。
	boneBuffer_ = CreateUploadBuffer(device, sizeof(Matrix4x4) * kMaxBoneCount);
	const HRESULT result = boneBuffer_->Map(0, nullptr, reinterpret_cast<void**>(&bones_));
	KUJATA_ASSERT(SUCCEEDED(result));

	// Skinned3D.VS.hlslのStructuredBuffer<float4x4>として読むための名札を、棚に置く。
	D3D12_SHADER_RESOURCE_VIEW_DESC viewDescription = {};
	viewDescription.Format = DXGI_FORMAT_UNKNOWN;
	viewDescription.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	viewDescription.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
	viewDescription.Buffer.FirstElement = 0;
	viewDescription.Buffer.NumElements = kMaxBoneCount;
	viewDescription.Buffer.StructureByteStride = sizeof(Matrix4x4);

	const UINT heapIndex = shaderResourceHeap_->Allocate();
	device->CreateShaderResourceView(boneBuffer_.Get(), &viewDescription, shaderResourceHeap_->GetCpuHandle(heapIndex));
	bonesGpuHandle_ = shaderResourceHeap_->GetGpuHandle(heapIndex);
}

} // namespace KujataEngine
