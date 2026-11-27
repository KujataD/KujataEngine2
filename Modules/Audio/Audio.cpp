#include "Audio.h"

#include <algorithm>
#include <cstdio>

#pragma comment(lib, "xaudio2.lib")

namespace KujataEngine {

std::vector<std::string> Audio::GetProvidedServices() {
	return { kAudioServiceName };
}

std::vector<std::string> Audio::GetRequiredServices() {
	return { kAssetLibraryServiceName };
}

void Audio::Startup(ServiceRegistry& services, FrameLoop& frameLoop) {
	assets_ = static_cast<IAssetLibrary*>(services.Get(kAssetLibraryServiceName));

	// XAudio2がCOMを使う。
	hasInitializedCom_ = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));

	isReady_ = CreateDevice();
	if (!isReady_) {
		printf("音を出す装置を使えなかったので、音を鳴らさずに続けます。\n");
	}

	// 受け取る側がIAudio*に戻せるように、void*にする前にIAudio*へ変換する。
	services.Register(kAudioServiceName, static_cast<IAudio*>(this));

	// 鳴り終わった音がたまらないように、毎フレーム片付ける。
	frameLoop.Register(kEndFrame, [this]() {
		CollectFinishedVoices();
	});
}

void Audio::Shutdown() {
	// 行き先より先に、そこへ流している音を消す。
	for (auto& [id, voice] : playingVoices_) {
		voice->DestroyVoice();
	}
	playingVoices_.clear();

	for (IXAudio2SubmixVoice*& busVoice : busVoices_) {
		if (busVoice != nullptr) {
			busVoice->DestroyVoice();
			busVoice = nullptr;
		}
	}
	if (masteringVoice_ != nullptr) {
		masteringVoice_->DestroyVoice();
		masteringVoice_ = nullptr;
	}
	xaudio2_.Reset();
	isReady_ = false;

	if (hasInitializedCom_) {
		CoUninitialize();
		hasInitializedCom_ = false;
	}
}

VoiceHandle Audio::Play(SoundHandle sound, float volume, bool loop, AudioBus bus) {
	if (!isReady_) {
		return {};
	}

	// 0番や範囲外の番号は波形が空で返るので、鳴らさない。
	const SoundData& data = assets_->GetSoundData(sound);
	if (data.pcmBytes.empty()) {
		return {};
	}
	const WAVEFORMATEX* format = reinterpret_cast<const WAVEFORMATEX*>(data.formatBytes.data());

	// 行き先ごとに音量を変えられるように、マスターではなく行き先へ流す。
	XAUDIO2_SEND_DESCRIPTOR send = {};
	send.pOutputVoice = busVoices_[static_cast<int>(bus)];
	XAUDIO2_VOICE_SENDS sends = {};
	sends.SendCount = 1;
	sends.pSends = &send;

	IXAudio2SourceVoice* voice = nullptr;
	if (FAILED(xaudio2_->CreateSourceVoice(&voice, format, 0, XAUDIO2_DEFAULT_FREQ_RATIO, nullptr, &sends))) {
		return {};
	}

	XAUDIO2_BUFFER buffer = {};
	buffer.pAudioData = data.pcmBytes.data();
	buffer.AudioBytes = static_cast<UINT32>(data.pcmBytes.size());
	buffer.Flags = XAUDIO2_END_OF_STREAM;
	buffer.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0;
	if (FAILED(voice->SubmitSourceBuffer(&buffer))) {
		voice->DestroyVoice();
		return {};
	}

	voice->SetVolume((std::max)(volume, 0.0f));
	voice->Start();

	VoiceHandle handle;
	handle.id = nextVoiceId_;
	nextVoiceId_ += 1;
	playingVoices_[handle.id] = voice;
	return handle;
}

void Audio::Stop(VoiceHandle voice) {
	auto found = playingVoices_.find(voice.id);
	if (found == playingVoices_.end()) {
		return;
	}
	found->second->DestroyVoice();
	playingVoices_.erase(found);
}

void Audio::SetVolume(VoiceHandle voice, float volume) {
	auto found = playingVoices_.find(voice.id);
	if (found == playingVoices_.end()) {
		return;
	}
	found->second->SetVolume((std::max)(volume, 0.0f));
}

bool Audio::IsPlaying(VoiceHandle voice) {
	auto found = playingVoices_.find(voice.id);
	if (found == playingVoices_.end()) {
		return false;
	}

	// 片付けはフレームの終わりなので、鳴り終わったかはここでも確かめる。
	XAUDIO2_VOICE_STATE state = {};
	found->second->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
	return state.BuffersQueued > 0;
}

void Audio::SetBusVolume(AudioBus bus, float volume) {
	if (!isReady_) {
		return;
	}
	busVoices_[static_cast<int>(bus)]->SetVolume((std::max)(volume, 0.0f));
}

bool Audio::CreateDevice() {
	if (FAILED(XAudio2Create(&xaudio2_, 0, XAUDIO2_DEFAULT_PROCESSOR))) {
		return false;
	}
	if (FAILED(xaudio2_->CreateMasteringVoice(&masteringVoice_))) {
		return false;
	}

	// 行き先は、音を出す装置と同じチャンネル数と周波数で作る。
	XAUDIO2_VOICE_DETAILS details = {};
	masteringVoice_->GetVoiceDetails(&details);
	for (IXAudio2SubmixVoice*& busVoice : busVoices_) {
		if (FAILED(xaudio2_->CreateSubmixVoice(&busVoice, details.InputChannels, details.InputSampleRate))) {
			return false;
		}
	}
	return true;
}

void Audio::CollectFinishedVoices() {
	for (auto iterator = playingVoices_.begin(); iterator != playingVoices_.end();) {
		XAUDIO2_VOICE_STATE state = {};
		iterator->second->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
		if (state.BuffersQueued == 0) {
			iterator->second->DestroyVoice();
			iterator = playingVoices_.erase(iterator);
		} else {
			++iterator;
		}
	}
}

} // namespace KujataEngine
