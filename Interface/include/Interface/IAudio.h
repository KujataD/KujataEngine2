#pragma once

#include "Interface/AssetHandle.h"

#include <cstdint>

namespace KujataEngine {

// ServiceRegistryに登録するときの名前。
const char* const kAudioServiceName = "Audio";

/// <summary>
/// 鳴らした1回分を指す番号で、0番は鳴っていないことを表す。
/// </summary>
struct VoiceHandle {
	uint32_t id = 0;
};

/// <summary>
/// まとめて音量を変えられる音の行き先。
/// </summary>
enum class AudioBus {
	kSoundEffect,
	kMusic,
	kCount,
};

/// <summary>
/// IAssetLibraryで読み込んだ音を、ゲームが鳴らすための窓口。
/// </summary>
class IAudio {
public:
	// Component::GetServiceが型から引く名前。
	static inline const char* const kServiceName = kAudioServiceName;

	virtual ~IAudio() = default;

	/// <summary>
	/// 音を鳴らし、同じ音を重ねて鳴らせるように1回ごとに別の番号を返す。
	/// </summary>
	virtual VoiceHandle Play(SoundHandle sound, float volume = 1.0f, bool loop = false, AudioBus bus = AudioBus::kSoundEffect) = 0;

	/// <summary>
	/// 鳴っている音を止める。
	/// </summary>
	virtual void Stop(VoiceHandle voice) = 0;

	/// <summary>
	/// 鳴っている音の音量を、1をそのままの大きさとして変える。
	/// </summary>
	virtual void SetVolume(VoiceHandle voice, float volume) = 0;

	/// <summary>
	/// まだ鳴っていればtrueを返す。
	/// </summary>
	virtual bool IsPlaying(VoiceHandle voice) = 0;

	/// <summary>
	/// 行き先ごとの音量を、1をそのままの大きさとして変える。
	/// </summary>
	virtual void SetBusVolume(AudioBus bus, float volume) = 0;
};

} // namespace KujataEngine
