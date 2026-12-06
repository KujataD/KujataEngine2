#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace KujataEngine {

/// <summary>
/// CSVのファイルを、行ごとのセルの並びとしてrowsに読み込む。表計算ツールが付ける先頭のBOMと、"で囲んだセルを扱う。
/// セルの中の改行は扱わない。開けなければrowsは変えず、errorMessageに理由を入れてfalseを返す。
/// </summary>
bool LoadCsvFile(const std::filesystem::path& filePath, std::vector<std::vector<std::string>>* rows, std::string* errorMessage);

} // namespace KujataEngine
