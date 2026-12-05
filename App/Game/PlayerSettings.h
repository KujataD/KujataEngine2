#pragma once

#include "Core/Math/Vector3.h"
#include "GunModel.h"

/// <summary>
/// 自機の調整項目で、GameSceneが自機の部品を作るときに渡す。
/// </summary>
struct PlayerSettings {
	// 最初のHP。
	int hp = 10;

	// 1秒に進む距離と、構えている間と走っている間に速さへ掛ける割合。
	float moveSpeed = 3.0f;
	float aimingSpeedScale = 0.5f;
	float sprintSpeedScale = 1.7f;

	// 手に持つ銃の見た目。
	GunModel gun;

	// 弾と弾の間隔で、単位は秒。
	float fireInterval = 0.25f;

	// 弾が1秒に進む距離と、1発で減らすHP。
	float bulletSpeed = 40.0f;
	int bulletDamage = 4;

	// 弾倉に入る弾の数と、リロードにかかる秒数。
	int magazineSize = 8;
	float reloadSeconds = 1.6f;

	// 当たり判定の箱の中心と大きさで、足元を原点としたモデルの長さ。
	KujataEngine::Vector3 colliderCenter = {0.0f, 0.33f, 0.03f};
	KujataEngine::Vector3 colliderSize = {0.4f, 0.66f, 0.4f};
};
