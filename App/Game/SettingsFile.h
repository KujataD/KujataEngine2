#pragma once

#include "EnemySettings.h"
#include "GameSettings.h"
#include "PlayerSettings.h"

#include <filesystem>
#include <string>

/// <summary>
/// 調整項目をJSONのファイルから読む。ファイルにない項目は今の値のままにする。
/// 読めないか型の違う項目があると、どの値も変えず、errorMessageに理由を入れてfalseを返す。
/// </summary>
bool LoadSettings(const std::filesystem::path& filePath, PlayerSettings* player, EnemySettings* enemy, GameSettings* game, std::string* errorMessage);

/// <summary>
/// 調整項目をJSONのファイルに書き出す。失敗するとerrorMessageに理由を入れてfalseを返す。
/// </summary>
bool SaveSettings(const std::filesystem::path& filePath, const PlayerSettings& player, const EnemySettings& enemy, const GameSettings& game, std::string* errorMessage);
