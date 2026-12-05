#pragma once

#include "CommandContext.h"
#include "Core/IModule.h"
#include "DepthBuffer.h"
#include "GpuDebugMessages.h"
#include "GpuDevice.h"
#include "Interface/IGpu.h"
#include "SwapChain.h"

namespace KujataEngine {

/// <summary>
/// GPUの部品を順番に動かして、毎フレーム画面に出すモジュール。
/// </summary>
class Gpu : public IModule, public IGpu {
public:
	std::vector<std::string> GetProvidedServices() override;
	std::vector<std::string> GetRequiredServices() override;

	void Startup(ServiceRegistry& services, FrameLoop& frameLoop) override;
	void Shutdown() override;

	ID3D12Device* GetDevice() override;
	ID3D12CommandQueue* GetCommandQueue() override;
	ID3D12GraphicsCommandList* GetCommandList() override;
	DXGI_FORMAT GetRenderTargetFormat() override;
	DXGI_FORMAT GetDepthFormat() override;
	uint32_t GetRenderTargetWidth() override;
	uint32_t GetRenderTargetHeight() override;
	uint64_t GetTimestampFrequency() override;
	void CreateDepthShaderView(D3D12_CPU_DESCRIPTOR_HANDLE destination) override;
	void BeginDepthRead(ID3D12GraphicsCommandList* list) override;
	void EndDepthRead(ID3D12GraphicsCommandList* list) override;
	void ExecuteImmediately(std::function<void(ID3D12GraphicsCommandList*)> recordCommands) override;

private:
	void BeginFrame();
	void EndFrame();
	void StopIfGpuErrorFound();

	/// <summary>
	/// ウィンドウの大きさが描き先と違えば、描き先と深度バッファを作り直す。大きさが0の間は作り直さない。
	/// </summary>
	void ResizeIfWindowChanged();

	IWindow* window_ = nullptr;

	// メンバーは宣言の逆順に破棄されるので、使われる側を先に宣言する。
	GpuDebugMessages debugMessages_;
	GpuDevice device_;
	CommandContext commandContext_;
	SwapChain swapChain_;
	DepthBuffer depthBuffer_;

	// BeginDepthReadからEndDepthReadまでの間はtrue。
	bool isReadingDepth_ = false;
};

} // namespace KujataEngine
