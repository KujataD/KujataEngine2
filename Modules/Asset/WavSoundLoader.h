#pragma once

#include "ISoundFileLoader.h"

namespace KujataEngine {

/// <summary>
/// WAVファイルを、解く必要がないので自前で読むクラス。
/// </summary>
class WavSoundLoader : public ISoundFileLoader {
public:
	bool Load(const std::filesystem::path& filePath, SoundData* result) override;
};

} // namespace KujataEngine
