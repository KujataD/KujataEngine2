#pragma once

#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "GunModel.h"

/// <summary>
/// 敵の調整項目で、GameSceneが敵の部品を作るときに渡す。
/// </summary>
struct EnemySettings {
	// 手に持たせる銃の見た目。
	GunModel gun;

	// 最初のHP。
	int hp = 10;

	// 相手へ向かって1秒に進む距離。
	float chaseSpeed = 1.5f;

	// 相手にこれより近づいたら向かうのをやめる距離と、そこからこれだけ離れたらまた向かう距離。
	float keepDistance = 3.0f;
	float resumeMargin = 1.0f;

	// ノイズの揺れで1秒に進む距離の目安と、揺れの速さ。
	float wanderSpeed = 1.0f;
	float wanderFrequency = 0.5f;

	// 相手が壁に隠れて回り込む間に、道順を調べ直す間隔の秒数。
	float repathSeconds = 0.5f;

	// HPがなくなってから消えるまでの秒数。
	float corpseSeconds = 1.5f;

	// 撃つ間隔で、単位は秒。
	float fireInterval = 1.0f;

	// 弾が1秒に進む距離と、1発で減らすHP。
	float bulletSpeed = 40.0f;
	int bulletDamage = 2;

	// 弾の色。
	KujataEngine::Vector4 bulletTint = {0.6f, 0.3f, 1.0f, 1.0f};

	// 当たり判定の箱の中心と大きさで、足元を原点としたモデルの長さ。
	KujataEngine::Vector3 colliderCenter = {0.0f, 0.33f, 0.03f};
	KujataEngine::Vector3 colliderSize = {0.4f, 0.66f, 0.4f};
};
