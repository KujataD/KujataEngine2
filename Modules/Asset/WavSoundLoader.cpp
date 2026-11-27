#include "WavSoundLoader.h"

#include <Windows.h>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <mmreg.h>

namespace KujataEngine {

/// <summary>
/// WAVファイルを区切るチャンクの先頭。
/// </summary>
struct ChunkHeader {
	char id[4];
	uint32_t size;
};

/// <summary>
/// チャンクの名前が4文字のidと同じならtrueを返す。
/// </summary>
static bool HasChunkId(const ChunkHeader& header, const char* id) {
	return std::memcmp(header.id, id, 4) == 0;
}

bool WavSoundLoader::Load(const std::filesystem::path& filePath, SoundData* result) {
	std::ifstream file(filePath, std::ios::binary);
	if (!file) {
		return false;
	}

	ChunkHeader riff = {};
	char waveId[4] = {};
	file.read(reinterpret_cast<char*>(&riff), sizeof(riff));
	file.read(waveId, sizeof(waveId));
	if (!file || !HasChunkId(riff, "RIFF") || std::memcmp(waveId, "WAVE", 4) != 0) {
		return false;
	}

	// 形式と波形のほかに説明などのチャンクが挟まるので、読み飛ばしながら探す。
	ChunkHeader chunk = {};
	while (file.read(reinterpret_cast<char*>(&chunk), sizeof(chunk))) {
		if (HasChunkId(chunk, "fmt ")) {
			// 短い形式でもWAVEFORMATEXとして読めるように、足りない分を0で埋める。
			result->formatBytes.assign((std::max)(static_cast<size_t>(chunk.size), sizeof(WAVEFORMATEX)), 0);
			file.read(reinterpret_cast<char*>(result->formatBytes.data()), chunk.size);
		} else if (HasChunkId(chunk, "data")) {
			result->pcmBytes.resize(chunk.size);
			file.read(reinterpret_cast<char*>(result->pcmBytes.data()), chunk.size);
		} else {
			file.seekg(chunk.size, std::ios::cur);
		}

		// チャンクは偶数バイトにそろえてあるので、奇数なら詰め物の1バイトを飛ばす。
		if (chunk.size % 2 == 1) {
			file.seekg(1, std::ios::cur);
		}
	}

	return !result->formatBytes.empty() && !result->pcmBytes.empty();
}

} // namespace KujataEngine
