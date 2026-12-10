#pragma once

#include "GraphicsKit/ConstantBuffer.h"
#include "GraphicsKit/RenderContext.h"
#include "Interface/IGpu.h"

#include <d3d12.h>
#include <filesystem>
#include <wrl/client.h>

namespace KujataEngine {

class IRenderPasses;
class ShaderResourceHeap;

/// <summary>
/// 画面効果の色を、下の画面とどう混ぜるか。
/// </summary>
enum class FullscreenBlend {
	// 出した色のアルファの分だけ、下の色と入れ替える。
	Alpha,

	// 下の色に、出した色を掛ける。
	Multiply,
};

/// <summary>
/// 渡されたピクセルシェーダーで、画面いっぱいに1回描く部品。
/// シェーダーは、b0で定数を、t0でテクスチャを1枚受け取れる。
/// </summary>
class FullscreenEffect {
public:
	/// <summary>
	/// シェーダーと描く設定を準備し、用意できなければログを出してfalseを返す。起動のときに1回だけ呼ぶ。
	/// constantsSizeは、Drawに渡す定数のバイト数。
	/// </summary>
	bool Initialize(IGpu* gpu, IRenderPasses* renderPasses, const std::filesystem::path& engineResourcesDirectory, const std::filesystem::path& pixelShaderPath, UINT constantsSize, FullscreenBlend blend);

	/// <summary>
	/// t0で読むテクスチャの名札を書く場所を返す。Initializeに成功した後だけ呼ぶ。
	/// </summary>
	D3D12_CPU_DESCRIPTOR_HANDLE GetTextureDestination();

	/// <summary>
	/// 定数を写して、画面全体を描く。深度バッファを描き先から外した状態で呼び、1フレームに1回までにする。
	/// Initializeに失敗していれば何もしない。
	/// </summary>
	void Draw(const RenderContext& context, const void* constants);

private:
	void CreateRootSignature(ID3D12Device* device);
	void CreatePipelineState(IGpu* gpu, const void* vertexShader, size_t vertexShaderSize, const void* pixelShader, size_t pixelShaderSize, FullscreenBlend blend);

	bool isReady_ = false;
	ShaderResourceHeap* shaderResourceHeap_ = nullptr;
	UINT textureIndex_ = 0;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;
	ConstantBuffer constantBuffer_;
};

} // namespace KujataEngine
