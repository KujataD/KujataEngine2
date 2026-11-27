#pragma once

#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "Interface/IAssetLibrary.h"
#include "Interface/IInputActions.h"
#include "SceneGraph/Scene.h"

/// <summary>
/// 見下ろし型シューティングの物を置き、リトライのたびに最初の状態へ置き直す。
/// </summary>
class GameScene {
public:
	/// <summary>
	/// 使うアクションを登録して最初の物を置き、リトライでも使うのでシーンが動く間は消さない。
	/// </summary>
	void Build(KujataEngine::Scene* scene, KujataEngine::IAssetLibrary* assets, KujataEngine::IInputActions* inputActions);

	// 床の一辺の長さと厚み。
	float floorSize = 40.0f;
	float floorThickness = 0.2f;

	// 自機から見たカメラの位置。
	KujataEngine::Vector3 cameraOffset = {0.0f, 20.0f, 0.0f};

	// 敵と自機の最初のHP。
	int enemyInitHP = 10;
	int playerInitHP = 10;

	// 自機の弾と敵の弾が1発で減らすHP。
	int bulletDamage = 2;
	int enemyBulletDamage = 2;

	// 敵が撃つ間隔で、単位は秒。
	float enemyFireInterval = 1.0f;

	// 敵の弾が1秒に進む距離。
	float enemyBulletSpeed = 4.0f;

	// 敵の中心から弾を出す位置までの距離で、敵の箱の外に出す。
	float enemyMuzzleDistance = 0.7f;

	// 敵の弾の色。
	KujataEngine::Vector4 enemyBulletTint = {0.6f, 0.3f, 1.0f, 1.0f};

private:
	/// <summary>
	/// ゲームの物を最初の状態で置く。
	/// </summary>
	void PlaceGameObjects();

	/// <summary>
	/// 今ある物を全部消して、最初の状態で置き直す。
	/// </summary>
	void Retry();

	/// <summary>
	/// 斜めから当たる光を置く。
	/// </summary>
	void CreateLight();

	/// <summary>
	/// 床として薄く広い立方体を置く。
	/// </summary>
	void CreateFloor();

	/// <summary>
	/// 自機の弾とほかの敵に当たり、targetへ揺れながら近づいて撃つ敵を置く。
	/// </summary>
	void CreateEnemy(const KujataEngine::Vector3& position, KujataEngine::GameObject* target, float noiseSeed);

	KujataEngine::Scene* scene_ = nullptr;
	KujataEngine::IAssetLibrary* assets_ = nullptr;
};
