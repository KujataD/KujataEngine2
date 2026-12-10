#pragma once

#include "Effects.h"
#include "GraphicsKit/ConstantBuffer.h"
#include "GraphicsKit/IRenderPass.h"
#include "GraphicsKit/IRenderPasses.h"
#include "GraphicsKit/ShaderCompiler.h"
#include "GraphicsKit/ShaderResourceHeap.h"
#include "GraphicsKit/Texture.h"
#include "Interface/IGpu.h"

#include <array>
#include <d3d12.h>
#include <filesystem>
#include <vector>
#include <wrl/client.h>

namespace KujataEngine {

/// <summary>
/// 預かった粒を、カメラに向いた板で描く工程。深度は比べるだけで書かない。
/// </summary>
class EffectPass : public IRenderPass {
public:
	/// <summary>
	/// シェーダーと描く設定とバッファを準備し、用意できなければログを出して、この工程だけ描かない。描く粒はEffectsから借りる。
	/// </summary>
	void Initialize(IGpu* gpu, IRenderPasses* renderPasses, const std::filesystem::path& resourcesDirectory, const std::vector<EffectSprite>* sprites,
	    const std::array<uint32_t, kEffectKindCount>* counts);

	/// <summary>
	/// 種類ごとの画像をGPUへ送る。フレームの外で呼び、2回目からは何もしない。
	/// </summary>
	void LoadImages(IGpu* gpu, const std::array<const ImageData*, kEffectKindCount>& images);

	void Execute(const RenderContext& context) override;

private:
	// RootSignatureの中で、カメラの定数バッファと、粒の一覧の表と、画像の表と、描き始める粒の番号が何番目の入口か。
	static const UINT kConstantsRootParameterIndex = 0;
	static const UINT kSpritesRootParameterIndex = 1;
	static const UINT kImageRootParameterIndex = 2;
	static const UINT kFirstSpriteRootParameterIndex = 3;

	void CreateRootSignature(ID3D12Device* device);
	void CreatePipelineState(IGpu* gpu, IDxcBlob* vertexShader, IDxcBlob* pixelShader);

	bool isReady_ = false;
	bool hasImages_ = false;
	std::array<Texture, kEffectKindCount> images_;
	const std::array<uint32_t, kEffectKindCount>* counts_ = nullptr;
	const std::vector<EffectSprite>* sprites_ = nullptr;
	ShaderResourceHeap* shaderResourceHeap_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;

	// CPUから毎フレーム書き込むバッファで、作った後はずっと書き込める状態にしておく。
	Microsoft::WRL::ComPtr<ID3D12Resource> buffer_;
	EffectSprite* mappedSprites_ = nullptr;
	D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle_ = {};

	ConstantBuffer constantBuffer_;
};

} // namespace KujataEngine
