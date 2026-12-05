#pragma once

#include "nlohmann/json.hpp"

#include <filesystem>
#include <string>

namespace KujataEngine {

// nlohmannの名前を書かずに済むようにする別名。
using Json = nlohmann::json;

/// <summary>
/// ファイルのJSONをjsonに読み込む。//と/* */のコメントは読み飛ばす。
/// 失敗するとjsonは変えず、errorMessageに理由を入れてfalseを返す。
/// </summary>
bool LoadJsonFile(const std::filesystem::path& filePath, Json* json, std::string* errorMessage);

/// <summary>
/// jsonをファイルに書き出し、フォルダがなければ作る。書いている途中で止まっても元のファイルが壊れないように、
/// 別のファイルに書いてから置き換える。失敗するとerrorMessageに理由を入れてfalseを返す。
/// </summary>
bool SaveJsonFile(const std::filesystem::path& filePath, const Json& json, std::string* errorMessage);

} // namespace KujataEngine
