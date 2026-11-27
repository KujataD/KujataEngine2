#include "MediaFoundationSoundLoader.h"

#include <Windows.h>
#include <algorithm>
#include <cstring>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl/client.h>

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")

namespace KujataEngine {

using Microsoft::WRL::ComPtr;

// 映像などが混ざったファイルでも、最初の音の流れだけを読む。
static const DWORD kAudioStream = static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM);

bool MediaFoundationSoundLoader::Load(const std::filesystem::path& filePath, SoundData* result) {
	if (!EnsureStarted()) {
		return false;
	}

	ComPtr<IMFSourceReader> reader;
	if (FAILED(MFCreateSourceReaderFromURL(filePath.c_str(), nullptr, &reader))) {
		return false;
	}
	reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE);
	reader->SetStreamSelection(kAudioStream, TRUE);

	// XAudio2は圧縮されたままでは鳴らせないので、PCMで受け取る。
	ComPtr<IMFMediaType> requestedType;
	if (FAILED(MFCreateMediaType(&requestedType))) {
		return false;
	}
	requestedType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
	requestedType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
	if (FAILED(reader->SetCurrentMediaType(kAudioStream, nullptr, requestedType.Get()))) {
		return false;
	}

	// 周波数やビット数はMedia Foundationが決めるので、決まった形式を受け取る。
	ComPtr<IMFMediaType> actualType;
	if (FAILED(reader->GetCurrentMediaType(kAudioStream, &actualType))) {
		return false;
	}
	WAVEFORMATEX* format = nullptr;
	UINT32 formatSize = 0;
	if (FAILED(MFCreateWaveFormatExFromMFMediaType(actualType.Get(), &format, &formatSize))) {
		return false;
	}
	result->formatBytes.assign((std::max)(static_cast<size_t>(formatSize), sizeof(WAVEFORMATEX)), 0);
	std::memcpy(result->formatBytes.data(), format, formatSize);
	CoTaskMemFree(format);

	while (true) {
		DWORD flags = 0;
		ComPtr<IMFSample> sample;
		if (FAILED(reader->ReadSample(kAudioStream, 0, nullptr, &flags, nullptr, &sample))) {
			return false;
		}
		if (flags & MF_SOURCE_READERF_ENDOFSTREAM) {
			break;
		}

		// 音のない区間ではサンプルが空で返るので、次へ進む。
		if (!sample) {
			continue;
		}

		ComPtr<IMFMediaBuffer> buffer;
		if (FAILED(sample->ConvertToContiguousBuffer(&buffer))) {
			continue;
		}
		BYTE* data = nullptr;
		DWORD length = 0;
		if (FAILED(buffer->Lock(&data, nullptr, &length))) {
			continue;
		}
		result->pcmBytes.insert(result->pcmBytes.end(), data, data + length);
		buffer->Unlock();
	}

	return !result->pcmBytes.empty();
}

void MediaFoundationSoundLoader::Shutdown() {
	if (hasStarted_) {
		MFShutdown();
		hasStarted_ = false;
	}
}

bool MediaFoundationSoundLoader::EnsureStarted() {
	if (hasStarted_) {
		return true;
	}
	if (hasFailedToStart_) {
		return false;
	}

	if (FAILED(MFStartup(MF_VERSION, MFSTARTUP_LITE))) {
		hasFailedToStart_ = true;
		return false;
	}
	hasStarted_ = true;
	return true;
}

} // namespace KujataEngine
