#include "StageData.h"

#include "Core/Csv/CsvFile.h"

#include <algorithm>
#include <cctype>
#include <map>

using namespace KujataEngine;

namespace {

/// <summary>
/// 表計算ツールと同じ、列の英字と行の番号でマスの場所を表す。
/// </summary>
std::string CellName(int column, int row) {
	std::string letters;
	for (int value = column; value >= 0; value = value / 26 - 1) {
		letters.insert(letters.begin(), static_cast<char>('A' + value % 26));
	}
	return letters + std::to_string(row + 1);
}

std::string Trim(const std::string& text) {
	const size_t first = text.find_first_not_of(" \t");
	if (first == std::string::npos) {
		return "";
	}
	return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

/// <summary>
/// 小文字1つと番号の巡回の点なら、敵の文字と番号を返してtrueを返す。
/// </summary>
bool ParsePatrolPoint(const std::string& cell, char* enemy, int* order) {
	if (cell.size() < 2 || cell.size() > 4 || !std::islower(static_cast<unsigned char>(cell[0]))) {
		return false;
	}
	if (!std::all_of(cell.begin() + 1, cell.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; })) {
		return false;
	}
	*enemy = cell[0];
	*order = std::stoi(cell.substr(1));
	return true;
}

} // namespace

Tile StageData::GetTile(int column, int row) const {
	if (column < 0 || column >= width || row < 0 || row >= depth) {
		return Tile::Floor;
	}
	return tiles[row * width + column];
}

Vector3 StageData::GetTileCenter(int column, int row) const {
	const float x = (static_cast<float>(column) + 0.5f - static_cast<float>(width) * 0.5f) * kTileSize;
	const float z = (static_cast<float>(depth) * 0.5f - static_cast<float>(row) - 0.5f) * kTileSize;
	return {x, 0.0f, z};
}

bool LoadStage(const std::filesystem::path& filePath, StageData* stage, std::string* errorMessage) {
	std::vector<std::vector<std::string>> rows;
	if (!LoadCsvFile(filePath, &rows, errorMessage)) {
		return false;
	}

	// 表計算ツールが後ろに残す空の行は、ステージに入れない。
	const auto isEmptyRow = [](const std::vector<std::string>& row) {
		return std::all_of(row.begin(), row.end(), [](const std::string& cell) { return Trim(cell).empty(); });
	};
	while (!rows.empty() && isEmptyRow(rows.back())) {
		rows.pop_back();
	}

	size_t width = 0;
	for (const std::vector<std::string>& row : rows) {
		width = std::max(width, row.size());
	}
	if (rows.empty() || width > StageData::kMaxSize || rows.size() > StageData::kMaxSize) {
		*errorMessage = "ステージは1から" + std::to_string(StageData::kMaxSize) + "マス四方までにします。";
		return false;
	}

	StageData loaded;
	loaded.width = static_cast<int>(width);
	loaded.depth = static_cast<int>(rows.size());
	loaded.tiles.assign(width * rows.size(), Tile::Floor);

	int playerCount = 0;
	int bombCount = 0;
	int exitCount = 0;
	// 敵の文字ごとの、番号の順に並ぶ巡回の点。
	std::map<char, std::map<int, Vector3>> patrols;
	for (int row = 0; row < loaded.depth; row++) {
		for (int column = 0; column < static_cast<int>(rows[row].size()); column++) {
			const std::string cell = Trim(rows[row][column]);
			const Vector3 center = loaded.GetTileCenter(column, row);
			char enemy = 0;
			int order = 0;
			if (cell.empty()) {
				continue;
			} else if (cell == "#") {
				loaded.tiles[row * width + column] = Tile::Wall;
			} else if (cell == "C") {
				loaded.tiles[row * width + column] = Tile::Crate;
			} else if (cell == "P") {
				loaded.playerStart = center;
				playerCount++;
			} else if (cell == "B") {
				loaded.bombPoint = center;
				bombCount++;
			} else if (cell == "E") {
				loaded.exitPoint = center;
				exitCount++;
			} else if (cell == "T") {
				loaded.targets.push_back(center);
			} else if (ParsePatrolPoint(cell, &enemy, &order)) {
				if (!patrols[enemy].emplace(order, center).second) {
					*errorMessage = CellName(column, row) + ": " + cell + " が2か所にあります。";
					return false;
				}
			} else {
				*errorMessage = CellName(column, row) + ": " + cell + " は使えない文字です。";
				return false;
			}
		}
	}
	if (loaded.targets.empty() && (playerCount != 1 || bombCount != 1 || exitCount != 1)) {
		*errorMessage = "P、B、Eは1つずつ置きます。";
		return false;
	}
	if (!loaded.targets.empty() && (playerCount != 1 || bombCount != 0 || exitCount != 0)) {
		*errorMessage = "的のあるステージは、Pを1つだけ置き、BとEは置きません。";
		return false;
	}

	for (const auto& [enemy, points] : patrols) {
		StageEnemy stageEnemy;
		for (const auto& [order, point] : points) {
			stageEnemy.patrolPoints.push_back(point);
		}
		loaded.enemies.push_back(stageEnemy);
	}

	*stage = loaded;
	return true;
}
