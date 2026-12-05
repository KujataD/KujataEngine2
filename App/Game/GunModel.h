#pragma once

#include "Core/Math/Vector3.h"

/// <summary>
/// 手に持たせる銃の見た目。
/// </summary>
struct GunModel {
	// 銃のモデル。
	const char* path = "Kenney/blaster-kit/Models/FBX format/blaster-b.fbx";

	// 銃のモデルの中で、手が握る位置と、弾が出る銃口の位置。
	KujataEngine::Vector3 gripPoint = {0.0f, -0.11f, 0.09f};
	KujataEngine::Vector3 muzzlePoint = {0.0f, 0.013f, -0.26f};

	// 銃のモデルに掛ける大きさで、キャラクターのモデルに対する倍率。
	float scale = 0.6f;
};
