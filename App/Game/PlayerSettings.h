#pragma once

#include "Core/Math/Vector3.h"
#include "GunModel.h"

/// <summary>
/// 自機の視界の調整項目。角度の単位はラジアン。
/// </summary>
struct VisionSettings {
	// 扇形の、向いている向きから片側への角度と、見える距離。
	float halfAngle = 0.9f;
	float range = 14.0f;

	// 向きに関係なく見える、すぐ近くの円の半径。
	float nearRadius = 2.5f;

	// 壁に当たった所から、奥へ明るくする距離。
	float wallRevealDepth = 0.5f;
};

/// <summary>
/// 弾の散らばりの調整項目。
/// </summary>
struct SpreadSettings {
	// 腰だめと、構えているときの、撃っていないときの円の半径。
	float hipRadius = 0.6f;
	float aimingRadius = 0.25f;

	// 1発ごとに広がる半径と、広がりの上限と、1秒に戻る半径。
	float bloomPerShot = 0.24f;
	float maxBloom = 3.0f;
	float bloomRecoverPerSecond = 2.5f;
};

/// <summary>
/// 反動の調整項目。
/// </summary>
struct RecoilSettings {
	// 1発ごとに照準を奥へ跳ねる距離と、そのばらつきと、横へ揺らす距離の最大。
	float kickForwardDistance = 0.5f;
	float kickForwardJitter = 0.08f;
	float kickSideJitter = 0.5f;

	// 構えている間に跳ねへ掛ける割合と、跳ねが1秒に戻る距離。
	float aimingKickScale = 0.5f;
	float recoverDistancePerSecond = 5.0f;

	// 1発ごとにカメラを押す距離。
	float cameraKickDistance = 0.12f;
};

/// <summary>
/// 自機が立てる音の調整項目で、距離は敵に聞こえる水平の距離。
/// </summary>
struct NoiseSettings {
	// 銃声と、歩き・走り・構えている間の足音が聞こえる距離。
	float gunshotRadius = 15.0f;
	float walkRadius = 3.0f;
	float sprintRadius = 8.0f;
	float aimingRadius = 1.0f;

	// 動いている間に足音を立てる間隔で、単位は秒。
	float footstepInterval = 0.4f;
};

/// <summary>
/// 自機の調整項目で、GameSceneが自機の部品へ写す。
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

	// 視界と、弾の散らばりと、反動。
	VisionSettings vision;
	SpreadSettings spread;
	RecoilSettings recoil;

	// 自機が立てる音。
	NoiseSettings noise;
};
