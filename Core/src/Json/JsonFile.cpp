#include "Core/Json/JsonFile.h"

#include <exception>
#include <fstream>
#include <system_error>

namespace KujataEngine {

bool LoadJsonFile(const std::filesystem::path& filePath, Json* json, std::string* errorMessage) {
	std::ifstream stream(filePath, std::ios::binary);
	if (!stream) {
		*errorMessage = "ファイルを開けません。";
		return false;
	}

	// 手で書き換えて壊れたファイルでも止まらないように、例外をここで受ける。
	try {
		*json = Json::parse(stream, nullptr, true, true);
	} catch (const std::exception& exception) {
		*errorMessage = exception.what();
		return false;
	}
	return true;
}

bool SaveJsonFile(const std::filesystem::path& filePath, const Json& json, std::string* errorMessage) {
	std::error_code error;
	if (filePath.has_parent_path()) {
		std::filesystem::create_directories(filePath.parent_path(), error);
		if (error) {
			*errorMessage = "フォルダを作れません。";
			return false;
		}
	}

	std::filesystem::path temporaryPath = filePath;
	temporaryPath += L".tmp";
	try {
		std::ofstream stream(temporaryPath, std::ios::binary | std::ios::trunc);
		stream << json.dump(1, '\t') << '\n';
		stream.close();
		if (!stream) {
			*errorMessage = "ファイルに書けません。";
			return false;
		}
	} catch (const std::exception& exception) {
		*errorMessage = exception.what();
		return false;
	}

	std::filesystem::rename(temporaryPath, filePath, error);
	if (error) {
		*errorMessage = "ファイルを置き換えられません。";
		return false;
	}
	return true;
}

} // namespace KujataEngine
