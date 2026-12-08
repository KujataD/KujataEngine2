#pragma once

#include "KujataEngine.h"

#include <filesystem>
#include <string>
#include <vector>

/// <summary>
/// ステージの1マスに置く物。
/// </summary>
enum class Tile {
	Floor,
	Wall,
	Crate,
};

/// <summary>
/// 敵1体分の配置。
/// </summary>
struct StageEnemy {
	// 順に回る点で、最初の点に敵を置く。
	std::vector<KujataEngine::Vector3> patrolPoints;
};

/// <summary>
/// 1辺がkTileSizeのマスを並べたステージで、原点を中心にする。表の1行目が奥(Zの正の向き)で、1列目が左になる。
/// </summary>
struct StageData {
	// マスの一辺の長さと、ステージの一辺のマスの数の上限。
	static constexpr float kTileSize = 1.0f;
	static constexpr int kMaxSize = 64;

	int width = 1;
	int depth = 1;

	// 表の上の行から順に、左から右へ並べたマスで、width×depth個。
	std::vector<Tile> tiles = {Tile::Floor};

	KujataEngine::Vector3 playerStart = {};
	KujataEngine::Vector3 bombPoint = {};
	KujataEngine::Vector3 exitPoint = {};
	std::vector<StageEnemy> enemies;

	// 撃つ練習の的を置く位置。
	std::vector<KujataEngine::Vector3> targets;

	/// <summary>
	/// 列と行のマスを返し、ステージの外は床にする。
	/// </summary>
	Tile GetTile(int column, int row) const;

	/// <summary>
	/// 列と行のマスの中心の、床の上の位置を返す。
	/// </summary>
	KujataEngine::Vector3 GetTileCenter(int column, int row) const;
};

/// <summary>
/// ステージのCSVを読む。空欄は床、#は壁、Cは木箱、Pは自機の開始位置、Bは爆弾の設置位置、Eは脱出口、Tは的で、
/// a1、a2のような小文字と番号は、その文字の敵が番号の順に回る点。
/// Tのない本番のステージはP、B、Eを1つずつ、Tのある練習のステージはPを1つだけ置き、BとEは置かない。
/// 間違いがあるとstageは変えず、errorMessageに場所と理由を入れてfalseを返す。
/// </summary>
bool LoadStage(const std::filesystem::path& filePath, StageData* stage, std::string* errorMessage);
