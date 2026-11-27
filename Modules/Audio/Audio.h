#pragma once

#include "Core/IModule.h"
#include "Interface/IAssetLibrary.h"
#include "Interface/IAudio.h"

#include <unordered_map>
#include <wrl/client.h>
#include <xaudio2.h>

namespace KujataEngine {

/// <summary>
/// AssetLibraryが読んだ音をXAudio2で鳴らし、IAudioとして他のモジュールやゲームへ渡すモジュール。
/// </summary>
class Audio : public IModule, public IAudio {
public:
	std::vector<std::string> GetProvidedServices() override;
	std::vector<std::string> GetRequiredServices() override;
	void Startup(ServiceRegistry& services, FrameLoop& frameLoop) override;
	void Shutdown() override;

	VoiceHandle Play(SoundHandle sound, float volume, bool loop, AudioBus bus) override;
	void Stop(VoiceHandle voice) override;
	void SetVolume(VoiceHandle voice, float volume) override;
	bool IsPlaying(VoiceHandle voice) override;
	void SetBusVolume(AudioBus bus, float volume) override;

private:
	static constexpr int kBusCount = static_cast<int>(AudioBus::kCount);

	/// <summary>
	/// 音を出す装置と行き先を作り、音を鳴らせる状態になればtrueを返す。
	/// </summary>
	bool CreateDevice();

	/// <summary>
	/// 最後まで鳴り終わった音を片付ける。
	/// </summary>
	void CollectFinishedVoices();

	IAssetLibrary* assets_ = nullptr;

	Microsoft::WRL::ComPtr<IXAudio2> xaudio2_;
	IXAudio2MasteringVoice* masteringVoice_ = nullptr;
	IXAudio2SubmixVoice* busVoices_[kBusCount] = {};

	// 音を出す装置がないPCでは、falseのまま全部の操作が何もしない。
	bool isReady_ = false;

	bool hasInitializedCom_ = false;

	std::unordered_map<uint32_t, IXAudio2SourceVoice*> playingVoices_;
	uint32_t nextVoiceId_ = 1;
};

} // namespace KujataEngine
