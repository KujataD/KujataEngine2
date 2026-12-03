#pragma once

#include "Core/Math/Matrix4x4.h"
#include "GpuAssetTable.h"
#include "GraphicsKit/ConstantBuffer.h"
#include "GraphicsKit/IRenderPass.h"
#include "GraphicsKit/IRenderPasses.h"
#include "GraphicsKit/ShaderCompiler.h"
#include "GraphicsKit/ShaderResourceHeap.h"
#include "Interface/IGpu.h"
#include "RenderQueue.h"

#include <d3d12.h>
#include <filesystem>
#include <wrl/client.h>

namespace KujataEngine {

/// <summary>
/// 骨で動かす不透明な物を、頂点シェーダーで頂点を骨の行列で運んで描く工程。光の計算はOpaquePassと同じ。
/// </summary>
class SkinnedPass : public IRenderPass {
public:
	// RootSignatureの中で、行列の定数バッファが何番目の入口か。
	static const UINT kTransformRootParameterIndex = 0;

	// RootSignatureの中で、テクスチャが何番目の入口か。
	static const UINT kTextureRootParameterIndex = 1;

	// RootSignatureの中で、光の定数バッファが何番目の入口か。
	static const UINT kLightRootParameterIndex = 2;

	// RootSignatureの中で、骨の行列の一覧が何番目の入口か。
	static const UINT kBonesRootParameterIndex = 3;

	/// <summary>
	/// シェーダーと描く設定とバッファを準備し、用意できなければログを出して、この工程だけ描かない。
	/// シェーダーのコンパイラと棚は登録口から、描く物の依頼とGPUに上げた資産はRendererから借りる。
	/// </summary>
	void Initialize(IGpu* gpu, IRenderPasses* renderPasses, const std::filesystem::path& resourcesDirectory, const RenderQueue* renderQueue, GpuAssetTable* gpuAssets);

	void Execute(const RenderContext& context) override;

private:
	/// <summary>
	/// 行列と光の定数バッファと、テクスチャと骨の行列の表を受け取る入口の一覧を作る。
	/// </summary>
	void CreateRootSignature(ID3D12Device* device);

	/// <summary>
	/// メッシュの頂点と、頂点ごとの骨と重みを読み、深度を書いて描く設定をまとめたPSOを作る。
	/// </summary>
	void CreatePipelineState(IGpu* gpu, IDxcBlob* vertexShader, IDxcBlob* pixelShader);

	/// <summary>
	/// 骨の行列を上限の数まで入れられるバッファと、シェーダーが読むための棚の名札を作る。
	/// </summary>
	void CreateBoneBuffer(ID3D12Device* device);

	bool isReady_ = false;
	bool hasWarnedTooManyDraws_ = false;
	bool hasWarnedTooManyBones_ = false;
	ShaderResourceHeap* shaderResourceHeap_ = nullptr;
	const RenderQueue* renderQueue_ = nullptr;
	GpuAssetTable* gpuAssets_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;
	ConstantBuffer transformBuffer_;
	ConstantBuffer lightBuffer_;

	// CPUから毎フレーム書き込むバッファで、作った後はずっと書き込める状態にしておく。
	Microsoft::WRL::ComPtr<ID3D12Resource> boneBuffer_;
	Matrix4x4* bones_ = nullptr;
	D3D12_GPU_DESCRIPTOR_HANDLE bonesGpuHandle_ = {};
};

} // namespace KujataEngine
