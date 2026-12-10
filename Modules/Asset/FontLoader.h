#pragma once

#include "Interface/FontData.h"

#include <filesystem>
#include <string>

namespace KujataEngine {

/// <summary>
/// 文字の画像の横に置いたJSONの表を読み、FontDataの文字の表を作るクラス。画像そのものは読まない。
/// </summary>
class FontLoader {
public:
	/// <summary>
	/// JSONを読んでfontのtexture以外を埋め、texturePathに画像のパスを入れる。
	/// 失敗するとerrorMessageに理由を入れてfalseを返す。
	/// </summary>
	bool Load(const std::filesystem::path& filePath, FontData* font, std::filesystem::path* texturePath, std::string* errorMessage);
};

} // namespace KujataEngine
