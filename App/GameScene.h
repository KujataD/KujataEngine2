#pragma once

#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "Interface/AssetHandle.h"
#include "Interface/IAssetLibrary.h"
#include "Interface/IInputActions.h"
#include "Interface/ILineRenderer.h"
#include "Interface/IPhysicsQuery.h"
#include "Interface/ITime.h"
#include "Interface/IWindow.h"
#include "SceneGraph/Scene.h"

class PlayerController;
class Recoil;
class Weapon;

namespace KujataEngine {
class Animator;
class Camera;
class SpriteRenderer;
}

/// <summary>
/// 見下ろし型シューティングのシーンを組み、リトライのたびに置き直す。
/// </summary>
class GameScene {
public:
	GameScene(KujataEngine::Scene* scene, KujataEngine::IAssetLibrary* assets, KujataEngine::IInputActions* inputActions, KujataEngine::ITime* time, KujataEngine::IWindow* window, KujataEngine::ILineRenderer* lineRenderer, KujataEngine::IPhysicsQuery* physicsQuery);

	/// <summary>
	/// アクションとコードで作るメッシュを1回だけ用意し、ゲームの物を置く。GPUへ上げるのが起動のときだけなので、Prepareより前に呼ぶ。
	/// </summary>
	void Build();

	// 床の一辺の長さと厚み。
	float floorSize = 40.0f;
	float floorThickness = 0.2f;

	// 床の画像1枚が並ぶ一辺の長さ。
	float floorTileSize = 2.0f;

	// 自機から見たカメラの位置。
	KujataEngine::Vector3 cameraOffset = {0.0f, 15.0f, 0.0f};

	// 敵と自機の最初のHP。
	int enemyInitHP = 10;
	int playerInitHP = 10;

	// 自機の弾と敵の弾が1発で減らすHP。
	int playerBulletDamage = 2;
	int enemyBulletDamage = 2;

	// 自機の銃の、弾と弾の間隔で、単位は秒。
	float playerFireInterval = 0.12f;

	// 自機の弾が1秒に進む距離。
	float playerBulletSpeed = 40.0f;

	// 自機の銃の弾倉に入る弾の数と、リロードにかかる秒数。
	int playerMagazineSize = 30;
	float playerReloadSeconds = 1.6f;

	// 自機と敵のモデルの大きさの倍率で、背が1くらいになる。
	float characterModelScale = 1.5f;

	// 足元から弾を出す高さで、自機と敵の体の真ん中に合わせる。
	float characterMuzzleHeight = 0.5f;

	// 敵が撃つ間隔で、単位は秒。
	float enemyFireInterval = 1.0f;

	// 敵の弾が1秒に進む距離。
	float enemyBulletSpeed = 4.0f;

	// 敵の中心から弾を出す位置までの距離で、敵の箱の外に出す。
	float enemyMuzzleDistance = 0.7f;

	// 敵の弾の色。
	KujataEngine::Vector4 enemyBulletTint = {0.6f, 0.3f, 1.0f, 1.0f};

	// 壁の色。
	KujataEngine::Vector4 wallTint = {0.45f, 0.5f, 0.6f, 1.0f};

private:
	// 床の画像。
	static constexpr const char* kFloorTexturePath = "Kenney/prototype-textures/PNG/Dark/texture_01.png";

	// 自機のモデル。
	static constexpr const char* kPlayerModelPath = "Kenney/mini-characters/Models/FBX format/character-male-a.fbx";

	// 敵のモデルの数と、敵ごとに順に使うモデル。
	static constexpr int kEnemyCount = 3;
	static constexpr const char* kEnemyModelPaths[kEnemyCount] = {
	    "Kenney/mini-characters/Models/FBX format/character-male-b.fbx",
	    "Kenney/mini-characters/Models/FBX format/character-male-d.fbx",
	    "Kenney/mini-characters/Models/FBX format/character-female-c.fbx",
	};

	// 敵を置く位置と、敵ごとに別の揺れ方にするノイズの種。
	static constexpr KujataEngine::Vector3 kEnemyPositions[kEnemyCount] = {{-2.5f, 0.0f, 4.0f}, {0.0f, 0.0f, 4.0f}, {2.5f, 0.0f, 4.0f}};
	static constexpr float kEnemyNoiseSeeds[kEnemyCount] = {0.0f, -10.0f, 10.0f};

	// 壁の中心の位置と大きさで、床の上に立つように中心の高さを大きさの半分にする。
	static constexpr int kWallCount = 3;
	static constexpr KujataEngine::Vector3 kWallPositions[kWallCount] = {{-3.0f, 1.0f, 1.5f}, {4.0f, 1.0f, 0.0f}, {-6.0f, 1.0f, -3.0f}};
	static constexpr KujataEngine::Vector3 kWallSizes[kWallCount] = {{4.0f, 2.0f, 0.5f}, {0.5f, 2.0f, 5.0f}, {0.5f, 2.0f, 4.0f}};

	// 自機を置く位置。
	static constexpr KujataEngine::Vector3 kPlayerPosition = {0.0f, 0.0f, -1.0f};

	// 自機と敵のモデルに合わせた当たり判定の箱で、足元を原点としたモデルの長さ。
	static constexpr KujataEngine::Vector3 kCharacterColliderCenter = {0.0f, 0.33f, 0.03f};
	static constexpr KujataEngine::Vector3 kCharacterColliderSize = {0.77f, 0.66f, 0.4f};

	/// <summary>
	/// ゲームの物を最初の状態で置く。
	/// </summary>
	void PlaceGameObjects();

	/// <summary>
	/// 今の物を全部消す印を付けて、最初の状態で置き直す。
	/// </summary>
	void Retry();

	/// <summary>
	/// 斜めから当たる光を置く。
	/// </summary>
	void CreateLight();

	/// <summary>
	/// 床として薄く広い箱を置く。メッシュは床の大きさで作ってあるので、大きさは掛けない。
	/// </summary>
	void CreateFloor();

	/// <summary>
	/// 人と弾を止め、視界を遮る箱の壁を置く。
	/// </summary>
	void CreateWall(const KujataEngine::Vector3& position, const KujataEngine::Vector3& size);

	/// <summary>
	/// 自機を置き、カメラと照準も一緒に置いて、自機を返す。
	/// </summary>
	KujataEngine::GameObject* CreatePlayer();

	/// <summary>
	/// 骨で動かすモデルと、そのアニメーションを再生する部品をgameObjectに付け、再生する部品を返す。
	/// </summary>
	KujataEngine::Animator* AddAnimatedModel(KujataEngine::GameObject* gameObject, const KujataEngine::ModelHandles& model);

	/// <summary>
	/// 自機の弾とほかの敵に当たり、targetへ揺れながら近づいて撃つ敵を置く。
	/// </summary>
	void CreateEnemy(const KujataEngine::ModelHandles& model, const KujataEngine::Vector3& position, KujataEngine::GameObject* target, float noiseSeed);

	/// <summary>
	/// 画面に貼る画像を1枚だけ持つ物を置く。位置と大きさは持ち主のコンポーネントが毎フレーム決める。
	/// </summary>
	KujataEngine::SpriteRenderer* CreateHudSprite(KujataEngine::TextureHandle texture, int sortingOrder);

	/// <summary>
	/// 照準と残りの弾のバーを置く。
	/// </summary>
	void CreateCrosshairHud(PlayerController* player, Weapon* weapon, Recoil* recoil, const KujataEngine::Camera* camera);

	KujataEngine::Scene* scene_;
	KujataEngine::IAssetLibrary* assets_;
	KujataEngine::IInputActions* inputActions_;
	KujataEngine::ITime* time_;
	KujataEngine::IWindow* window_;
	KujataEngine::ILineRenderer* lineRenderer_;
	KujataEngine::IPhysicsQuery* physicsQuery_;

	// コードで作るメッシュで、リトライでも作り直さずに使い回す。
	KujataEngine::MeshHandle floorMesh_;
};
