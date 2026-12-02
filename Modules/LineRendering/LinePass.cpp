#include "LinePass.h"

#include "Core/Assert.h"
#include "GraphicsKit/RootSignature.h"
#include "GraphicsKit/UploadBuffer.h"

#include <cstddef>
#include <cstdio>
#include <cstring>

using Microsoft::WRL::ComPtr;

namespace KujataEngine {

// 4つのシェーダーのLineConstantsと並びを合わせ、HLSLの16バイトの区切りに合うように詰め物を入れる。
struct LineConstants {
	Matrix4x4 viewProjection;
	Matrix4x4 view;
	Matrix4x4 projection;
	float viewportWidth;
	float viewportHeight;
	float padding[2];
};
static_assert(sizeof(LineConstants) == 208, "LineConstantsの大きさが変わったら線のシェーダーも直す。");
static_assert(sizeof(LineVertex) == 28, "LineVertexの大きさが変わったら入力の設定とLine.VS.hlslも直す。");
static_assert(sizeof(ThickLineSegment) == 48, "ThickLineSegmentの大きさが変わったらThickLine.VS.hlslも直す。");

// 太い線1本を、三角形2つ分の6頂点で描く。
static const UINT kVerticesPerThickLine = 6;

void LinePass::Initialize(IGpu* gpu, IRenderPasses* renderPasses, const std::filesystem::path& resourcesDirectory, const LineBatches* batches) {
	batches_ = batches;
	shaderResourceHeap_ = renderPasses->GetShaderResourceHeap();

	const std::filesystem::path shaderDirectory = resourcesDirectory / L"Shaders";
	ShaderCompiler* shaderCompiler = renderPasses->GetShaderCompiler();
	ComPtr<IDxcBlob> thinVertexShader = shaderCompiler->Compile((shaderDirectory / L"Line.VS.hlsl").wstring(), L"vs_6_0");
	ComPtr<IDxcBlob> thinPixelShader = shaderCompiler->Compile((shaderDirectory / L"Line.PS.hlsl").wstring(), L"ps_6_0");
	ComPtr<IDxcBlob> thickVertexShader = shaderCompiler->Compile((shaderDirectory / L"ThickLine.VS.hlsl").wstring(), L"vs_6_0");
	ComPtr<IDxcBlob> thickPixelShader = shaderCompiler->Compile((shaderDirectory / L"ThickLine.PS.hlsl").wstring(), L"ps_6_0");

	// シェーダーの書き間違いは普通に起きるので、止めずに描かないだけにする。
	if (thinVertexShader == nullptr || thinPixelShader == nullptr || thickVertexShader == nullptr || thickPixelShader == nullptr) {
		printf("線のシェーダーを準備できなかったので、線を描きません。\n");
		return;
	}

	// 棚は満杯になると増やせないので、止めずに線を描かないだけにする。
	if (shaderResourceHeap_->GetFreeSlotCount() < kThickLineListCount) {
		printf("棚に空きがないので、線を描きません。\n");
		return;
	}

	ID3D12Device* device = gpu->GetDevice();
	CreateRootSignature(device);
	thinDepthTestedState_ = CreatePipelineState(gpu, thinVertexShader.Get(), thinPixelShader.Get(), true, true, LineBlend::Alpha);
	thinAlwaysVisibleState_ = CreatePipelineState(gpu, thinVertexShader.Get(), thinPixelShader.Get(), true, false, LineBlend::Alpha);

	// 毎フレーム書き込むので、CPUから書けるバッファを上限の分だけ作り、開いたままにする。
	thinVertexBuffer_ = CreateUploadBuffer(device, sizeof(LineVertex) * 2 * kMaxThinLineCount);
	HRESULT result = thinVertexBuffer_->Map(0, nullptr, reinterpret_cast<void**>(&thinVertices_));
	KUJATA_ASSERT(SUCCEEDED(result));

	// 1つに全部が来ることもあるので、どれも上限の本数まで入れられるようにする。
	IDxcBlob* thickVS = thickVertexShader.Get();
	IDxcBlob* thickPS = thickPixelShader.Get();
	thickLists_[0] = CreateThickLineList(device, &batches_->thickDepthTested, CreatePipelineState(gpu, thickVS, thickPS, false, true, LineBlend::Alpha));
	thickLists_[1] = CreateThickLineList(device, &batches_->thickScreenDepthTested, CreatePipelineState(gpu, thickVS, thickPS, false, true, LineBlend::Screen));
	thickLists_[2] = CreateThickLineList(device, &batches_->thickAlwaysVisible, CreatePipelineState(gpu, thickVS, thickPS, false, false, LineBlend::Alpha));
	thickLists_[3] = CreateThickLineList(device, &batches_->thickScreenAlwaysVisible, CreatePipelineState(gpu, thickVS, thickPS, false, false, LineBlend::Screen));

	constantBuffer_.Initialize(device, sizeof(LineConstants), 1);
	isReady_ = true;
}

void LinePass::Execute(const RenderContext& context) {
	if (!isReady_) {
		return;
	}

	const UINT thinDepthTestedCount = static_cast<UINT>(batches_->thinDepthTested.size());
	const UINT thinAlwaysVisibleCount = static_cast<UINT>(batches_->thinAlwaysVisible.size());
	UINT thickCount = 0;
	for (const ThickLineList& thickList : thickLists_) {
		thickCount += static_cast<UINT>(thickList.source->size());
	}
	if (thinDepthTestedCount + thinAlwaysVisibleCount + thickCount == 0) {
		return;
	}

	// Gpuが毎フレーム完了を待つので、前のフレームの線を上書きしてもGPUはもう読んでいない。
	// 細い線は深度テストありの線を前に、なしの線を後ろに続けて置き、描くときは始める位置をずらす。
	std::memcpy(thinVertices_, batches_->thinDepthTested.data(), sizeof(LineVertex) * thinDepthTestedCount);
	std::memcpy(thinVertices_ + thinDepthTestedCount, batches_->thinAlwaysVisible.data(), sizeof(LineVertex) * thinAlwaysVisibleCount);
	for (const ThickLineList& thickList : thickLists_) {
		std::memcpy(thickList.segments, thickList.source->data(), sizeof(ThickLineSegment) * thickList.source->size());
	}

	LineConstants constants = {};
	constants.viewProjection = context.viewProjection;
	constants.view = context.view;
	constants.projection = context.projection;
	constants.viewportWidth = context.targetWidth;
	constants.viewportHeight = context.targetHeight;
	constantBuffer_.Write(0, &constants);

	ID3D12GraphicsCommandList* list = context.commandList;

	// 工程ごとに独立させるため、前の工程と同じ範囲をここでも設定する。
	const D3D12_VIEWPORT viewport = { 0.0f, 0.0f, context.targetWidth, context.targetHeight, 0.0f, 1.0f };
	const D3D12_RECT scissor = { 0, 0, static_cast<LONG>(context.targetWidth), static_cast<LONG>(context.targetHeight) };
	list->RSSetViewports(1, &viewport);
	list->RSSetScissorRects(1, &scissor);

	list->SetGraphicsRootSignature(rootSignature_.Get());
	shaderResourceHeap_->Bind(list);
	constantBuffer_.Bind(list, kConstantsRootParameterIndex, 0);

	if (thinDepthTestedCount + thinAlwaysVisibleCount > 0) {
		D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
		vertexBufferView.BufferLocation = thinVertexBuffer_->GetGPUVirtualAddress();
		vertexBufferView.SizeInBytes = sizeof(LineVertex) * (thinDepthTestedCount + thinAlwaysVisibleCount);
		vertexBufferView.StrideInBytes = sizeof(LineVertex);
		list->IASetVertexBuffers(0, 1, &vertexBufferView);
		list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_LINELIST);

		if (thinDepthTestedCount > 0) {
			list->SetPipelineState(thinDepthTestedState_.Get());
			list->DrawInstanced(thinDepthTestedCount, 1, 0, 0);
		}
		if (thinAlwaysVisibleCount > 0) {
			list->SetPipelineState(thinAlwaysVisibleState_.Get());
			list->DrawInstanced(thinAlwaysVisibleCount, 1, thinDepthTestedCount, 0);
		}
	}

	if (thickCount > 0) {
		// 頂点の入力は使わず、頂点シェーダーが頂点の番号から何本目の線のどの角かを求める。
		list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		for (const ThickLineList& thickList : thickLists_) {
			const UINT count = static_cast<UINT>(thickList.source->size());
			if (count == 0) {
				continue;
			}
			list->SetPipelineState(thickList.pipelineState.Get());
			list->SetGraphicsRootDescriptorTable(kThickLinesRootParameterIndex, thickList.gpuHandle);
			list->DrawInstanced(count * kVerticesPerThickLine, 1, 0, 0);
		}
	}
}

void LinePass::CreateRootSignature(ID3D12Device* device) {
	const D3D12_DESCRIPTOR_RANGE thickLinesRange = MakeSingleRange(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 0);

	D3D12_ROOT_PARAMETER rootParameters[2] = {};

	// b0で、頂点シェーダーがカメラの行列と画面の大きさを受け取る。
	rootParameters[kConstantsRootParameterIndex] = MakeConstantsParameter(0, D3D12_SHADER_VISIBILITY_VERTEX);

	// t0で、太い線の頂点シェーダーが線の一覧を受け取る。細い線のPSOでは使わない。
	rootParameters[kThickLinesRootParameterIndex] = MakeTableParameter(&thickLinesRange, D3D12_SHADER_VISIBILITY_VERTEX);

	// 細い線は頂点の入力を使うので、入力の設定を許す旗を立てる。
	D3D12_ROOT_SIGNATURE_DESC description = {};
	description.NumParameters = _countof(rootParameters);
	description.pParameters = rootParameters;
	description.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
	rootSignature_ = CreateRootSignatureFromDescription(device, description);
}

ThickLineList LinePass::CreateThickLineList(ID3D12Device* device, const std::vector<ThickLineSegment>* source, ComPtr<ID3D12PipelineState> pipelineState) {
	ThickLineList list;
	list.source = source;
	list.pipelineState = pipelineState;

	// 毎フレーム書き込むので、CPUから書けるバッファを開いたままにする。同じバッファを上書きするので、名札は1回作ればよい。
	list.buffer = CreateUploadBuffer(device, sizeof(ThickLineSegment) * kMaxThickLineCount);
	const HRESULT result = list.buffer->Map(0, nullptr, reinterpret_cast<void**>(&list.segments));
	KUJATA_ASSERT(SUCCEEDED(result));

	// ThickLine.VS.hlslのStructuredBuffer<ThickLine>として読むための名札を、棚に置く。
	D3D12_SHADER_RESOURCE_VIEW_DESC viewDescription = {};
	viewDescription.Format = DXGI_FORMAT_UNKNOWN;
	viewDescription.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	viewDescription.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
	viewDescription.Buffer.FirstElement = 0;
	viewDescription.Buffer.NumElements = kMaxThickLineCount;
	viewDescription.Buffer.StructureByteStride = sizeof(ThickLineSegment);

	const UINT heapIndex = shaderResourceHeap_->Allocate();
	device->CreateShaderResourceView(list.buffer.Get(), &viewDescription, shaderResourceHeap_->GetCpuHandle(heapIndex));
	list.gpuHandle = shaderResourceHeap_->GetGpuHandle(heapIndex);
	return list;
}

ComPtr<ID3D12PipelineState> LinePass::CreatePipelineState(IGpu* gpu, IDxcBlob* vertexShader, IDxcBlob* pixelShader, bool isThin, bool depthTest, LineBlend blend) {
	// LineVertexとLine.VS.hlslのVertexInputと並びを合わせる。
	D3D12_INPUT_ELEMENT_DESC inputElements[2] = {};
	inputElements[0].SemanticName = "POSITION";
	inputElements[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	inputElements[0].AlignedByteOffset = offsetof(LineVertex, position);
	inputElements[0].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
	inputElements[1].SemanticName = "COLOR";
	inputElements[1].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	inputElements[1].AlignedByteOffset = offsetof(LineVertex, color);
	inputElements[1].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;

	D3D12_GRAPHICS_PIPELINE_STATE_DESC description = {};
	description.pRootSignature = rootSignature_.Get();
	description.VS = { vertexShader->GetBufferPointer(), vertexShader->GetBufferSize() };
	description.PS = { pixelShader->GetBufferPointer(), pixelShader->GetBufferSize() };

	// 太い線は頂点の入力を使わない。
	if (isThin) {
		description.InputLayout = { inputElements, _countof(inputElements) };
		description.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
	} else {
		description.InputLayout = { nullptr, 0 };
		description.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	}

	// 色のアルファで下と混ぜ、薄い線は透けて見えるようにする。画面のアルファは変えない。
	D3D12_RENDER_TARGET_BLEND_DESC& blendState = description.BlendState.RenderTarget[0];
	blendState.BlendEnable = TRUE;
	blendState.SrcBlend = D3D12_BLEND_SRC_ALPHA;
	blendState.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
	blendState.BlendOp = D3D12_BLEND_OP_ADD;
	blendState.SrcBlendAlpha = D3D12_BLEND_ZERO;
	blendState.DestBlendAlpha = D3D12_BLEND_ONE;
	blendState.BlendOpAlpha = D3D12_BLEND_OP_ADD;
	blendState.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

	// スクリーンは「色 ×（1 − 下の色）＋ 下の色」で、重ねるほど白へ近づくが超えない。
	if (blend == LineBlend::Screen) {
		blendState.SrcBlend = D3D12_BLEND_INV_DEST_COLOR;
		blendState.DestBlend = D3D12_BLEND_ONE;
	}
	description.SampleMask = UINT32_MAX;

	// 板の表と裏を気にしなくて済むように、どちら向きの三角形も描く。
	description.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
	description.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
	description.RasterizerState.DepthClipEnable = TRUE;
	description.NumRenderTargets = 1;
	description.RTVFormats[0] = gpu->GetRenderTargetFormat();

	// 深度は読むだけで書かないので、線は物に隠れるが、線どうしや後の描画は隠さない。
	description.DepthStencilState.DepthEnable = depthTest ? TRUE : FALSE;
	description.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
	description.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
	description.DSVFormat = gpu->GetDepthFormat();
	description.SampleDesc.Count = 1;

	ComPtr<ID3D12PipelineState> pipelineState;
	const HRESULT result = gpu->GetDevice()->CreateGraphicsPipelineState(&description, IID_PPV_ARGS(&pipelineState));
	KUJATA_ASSERT(SUCCEEDED(result));
	return pipelineState;
}

} // namespace KujataEngine
