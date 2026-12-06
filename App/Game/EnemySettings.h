#pragma once

#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "GunModel.h"

/// <summary>
/// 敵の調整項目で、GameSceneが敵の部品へ写す。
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

	// 巡回で1秒に進む距離と、点に着いてから次へ向かうまでの秒数。
	float patrolSpeed = 1.0f;
	float patrolWaitSeconds = 1.0f;

	// 巡回中に自機に気づく距離と、向いている向きから片側への角度(ラジアン)。
	float detectDistance = 6.0f;
	float detectHalfAngle = 0.9f;

	// 自機からこの距離より遠い敵は、AIを動かさず止めておく。
	float aiUpdateRadius = 25.0f;

	// 音を聞いてから巡回に戻るまでの秒数と、調べに行く速さと、敵の銃声が聞こえる距離。
	float alertSeconds = 8.0f;
	float alertSpeed = 1.5f;

	// 攻撃中に相手が見えなくなってから警戒に下がるまでの秒数と、追った先で見渡す回る速さ(ラジアン/秒)。
	float loseSightSeconds = 8.0f;
	float lookAroundSpeed = 2.0f;
	float gunshotNoiseRadius = 10.0f;

	// 頭の上の目の画像の高さと大きさと、状態ごとの色。
	float markerHeight = 2.4f;
	float markerSize = 0.8f;
	KujataEngine::Vector4 patrolMarkerColor = {0.75f, 0.75f, 0.75f, 1.0f};
	KujataEngine::Vector4 alertMarkerColor = {1.0f, 0.85f, 0.1f, 1.0f};
	KujataEngine::Vector4 attackMarkerColor = {1.0f, 0.15f, 0.1f, 1.0f};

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
