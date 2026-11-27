#pragma once

#include "ISoundFileLoader.h"

namespace KujataEngine {

/// <summary>
/// mp3などの圧縮された音を、Media Foundationで波形に解くクラス。
/// </summary>
class MediaFoundationSoundLoader : public ISoundFileLoader {
public:
	bool Load(const std::filesystem::path& filePath, SoundData* result) override;

	/// <summary>
	/// Media Foundationを起動していたら終了する。
	/// </summary>
	void Shutdown();

private:
	/// <summary>
	/// Media Foundationを最初の1回だけ起動し、使えればtrueを返す。
	/// </summary>
	bool EnsureStarted();

	bool hasStarted_ = false;

	// 起動に失敗した環境で、読み込みのたびに試し直さないための印。
	bool hasFailedToStart_ = false;
};

} // namespace KujataEngine
