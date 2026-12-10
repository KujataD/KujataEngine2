#include "FontLoader.h"

#include "AssetPath.h"
#include "Core/Json/JsonFile.h"

#include <utility>

namespace KujataEngine {

bool FontLoader::Load(const std::filesystem::path& filePath, FontData* font, std::filesystem::path* texturePath, std::string* errorMessage) {
	Json json;
	if (!LoadJsonFile(filePath, &json, errorMessage)) {
		return false;
	}

	// 形の誤りは例外で届くので、ここで受けて失敗として返す。
	try {
		FontData loaded;
		loaded.fontSize = json.at("fontSize").get<float>();
		loaded.lineHeight = json.at("lineHeight").get<float>();
		loaded.atlasSize = {json.at("atlasWidth").get<float>(), json.at("atlasHeight").get<float>()};
		if (loaded.fontSize <= 0.0f || loaded.atlasSize.x <= 0.0f || loaded.atlasSize.y <= 0.0f) {
			*errorMessage = "fontSize と画像の大きさは正の数にする";
			return false;
		}

		for (const Json& entry : json.at("glyphs")) {
			Glyph glyph;
			glyph.position = {entry.at("x").get<float>(), entry.at("y").get<float>()};
			glyph.size = {entry.at("width").get<float>(), entry.at("height").get<float>()};
			glyph.advance = entry.at("advance").get<float>();
			loaded.glyphs[entry.at("code").get<uint32_t>()] = glyph;
		}

		// 画像の名前は、表のファイルがあるフォルダからの相対パス。
		*texturePath = (filePath.parent_path() / MakePathFromUtf8(json.at("texture").get<std::string>())).lexically_normal();
		*font = std::move(loaded);
	} catch (const Json::exception& exception) {
		*errorMessage = exception.what();
		return false;
	}
	return true;
}

} // namespace KujataEngine
