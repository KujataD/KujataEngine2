#include "GameScene.h"

#include "Core/Math/Matrix4x4.h"
#include "Game/AimCamera.h"
#include "Game/AimSpread.h"
#include "Game/CrosshairHud.h"
#include "Game/Enemy.h"
#include "Game/GameLayers.h"
#include "Game/GameRule.h"
#include "Game/Health.h"
#include "Game/PlayerController.h"
#include "Game/Recoil.h"
#include "Game/TiledBoxMesh.h"
#include "Game/Weapon.h"
#include "Physics/ColliderComponent.h"
#include "Physics/RigidbodyComponent.h"
#include "Renderer/Camera.h"
#include "Renderer/DirectionalLight.h"
#include "Renderer/MeshRenderer.h"
#include "Renderer/SpriteQuad.h"
#include "Renderer/SpriteRenderer.h"

#include <iterator>
#include <numbers>

using namespace KujataEngine;

// ----------------------------------------------
// 調整項目
// ----------------------------------------------

// 床の一辺の長さと厚み。
static constexpr float kFloorSize = 40.0f;
static constexpr float kFloorThickness = 0.2f;

// 床の画像と、画像1枚が並ぶ一辺の長さ。
static const char* const kFloorTexturePath = "Kenney/prototype-textures/PNG/Dark/texture_01.png";
static constexpr float kFloorTileSize = 2.0f;

// 自機から見たカメラの位置。
static const Vector3 kCameraOffset = {0.0f, 20.0f, 0.0f};

// 敵と自機の最初のHP。
static const int kEnemyInitHP = 10;
static const int kPlayerInitHP = 10;

// 自機の弾と敵の弾が1発で減らすHP。
static const int kBulletDamage = 2;
static const int kEnemyBulletDamage = 2;

// 自機の銃の、弾と弾の間隔で、単位は秒。
static constexpr float kPlayerFireInterval = 0.12f;

// 自機の弾が1秒に進む距離。
static constexpr float kPlayerBulletSpeed = 16.0f;

// 自機の銃の弾倉に入る弾の数と、リロードにかかる秒数。
static const int kPlayerMagazineSize = 30;
static constexpr float kPlayerReloadSeconds = 1.6f;

// 照準の画像で、中心の点と、散らばりに合わせて広がる構えたときと腰だめの目盛り。
static const char* const kCrosshairDotPath = "Kenney/crosshair-pack/PNG/Outline (2×)/crosshair-000.png";
static const char* const kCrosshairAimingRingPath = "Kenney/crosshair-pack/PNG/Outline (2×)/crosshair-020.png";
static const char* const kCrosshairHipRingPath = "Kenney/crosshair-pack/PNG/Outline (2×)/crosshair-129.png";

// 自機のモデル。
static const char* const kPlayerModelPath = "Kenney/mini-characters/Models/OBJ format/character-male-a.obj";

// 敵のモデルで、敵ごとに順に使う。
static const char* const kEnemyModelPaths[] = {
    "Kenney/mini-characters/Models/OBJ format/character-male-b.obj",
    "Kenney/mini-characters/Models/OBJ format/character-male-d.obj",
    "Kenney/mini-characters/Models/OBJ format/character-female-c.obj",
};

// 自機と敵のモデルの大きさの倍率で、背が1くらいになる。
static constexpr float kCharacterModelScale = 1.5f;

// 自機と敵のモデルに合わせた当たり判定の箱で、足元を原点としたモデルの長さ。
static const Vector3 kCharacterColliderCenter = {0.0f, 0.33f, 0.03f};
static const Vector3 kCharacterColliderSize = {0.77f, 0.66f, 0.4f};

// 足元から弾を出す高さで、自機と敵の体の真ん中に合わせる。
static constexpr float kCharacterMuzzleHeight = 0.5f;

// 敵が撃つ間隔で、単位は秒。
static constexpr float kEnemyFireInterval = 1.0f;

// 敵の弾が1秒に進む距離。
static constexpr float kEnemyBulletSpeed = 4.0f;

// 敵の中心から弾を出す位置までの距離で、敵の箱の外に出す。
static constexpr float kEnemyMuzzleDistance = 0.7f;

// 敵の弾の色。
static const Vector4 kEnemyBulletTint = {0.6f, 0.3f, 1.0f, 1.0f};

// ----------------------------------------------
// オブジェクト生成
// ----------------------------------------------

/// <summary>
/// コードで作るメッシュで、GPUへ上げるのは起動のときだけなので、1回だけ作ってリトライでも使い回す。
/// </summary>
struct SharedMeshes {
	MeshHandle floor;
	MeshHandle spriteQuad;
};

/// <summary>
/// 斜めから当たる光を置く。
/// </summary>
static void CreateLight(Scene* scene) {
	GameObject* light = scene->CreateGameObject();
	light->GetTransform().rotation_ = {0.9f, -0.5f, 0.0f};
	light->AddComponent(new DirectionalLight());
}

/// <summary>
/// 床として薄く広い箱を置く。meshは床の大きさで作った箱で、大きさは掛けない。
/// </summary>
static void CreateFloor(Scene* scene, IAssetLibrary* assets, MeshHandle mesh) {
	GameObject* floor = scene->CreateGameObject();
	floor->GetTransform().translation_ = {0.0f, -kFloorThickness * 0.5f, 0.0f};
	floor->AddComponent(new MeshRenderer(mesh, assets->LoadTexture(kFloorTexturePath)));
}

/// <summary>
/// 自機の弾とほかの敵に当たり、targetへ揺れながら近づいて撃つ敵を置く。
/// </summary>
static void CreateEnemy(Scene* scene, IAssetLibrary* assets, ITime* time, const ModelHandles& model, const Vector3& position, GameObject* target, float noiseSeed = 0.0f) {
	GameObject* enemy = scene->CreateGameObject();
	enemy->SetLayer(GameLayer::kEnemy);
	enemy->GetTransform().translation_ = position;
	enemy->GetTransform().scale_ = {kCharacterModelScale, kCharacterModelScale, kCharacterModelScale};
	enemy->AddComponent(new MeshRenderer(model.mesh, model.texture));

	BoxColliderComponent* collider = new BoxColliderComponent();
	collider->SetCenter(kCharacterColliderCenter);
	collider->SetSize(kCharacterColliderSize);
	collider->SetCollisionMask(GameLayer::ToMask(GameLayer::kPlayerBullet) | GameLayer::ToMask(GameLayer::kEnemy));
	enemy->AddComponent(collider);

	// 敵どうしが重ならないように押し出させ、床に当たり判定がないので重力は切る。
	RigidbodyComponent* rigidbody = new RigidbodyComponent();
	rigidbody->SetGravityScale(0.0f);
	enemy->AddComponent(rigidbody);

	Weapon* weapon = new Weapon(scene, time, assets->GetCubeMesh(), assets->GetWhiteTexture());
	weapon->interval = kEnemyFireInterval;
	weapon->bulletSpeed = kEnemyBulletSpeed;
	weapon->bulletDamage = kEnemyBulletDamage;
	weapon->bulletTint = kEnemyBulletTint;
	weapon->muzzleDistance = kEnemyMuzzleDistance;
	weapon->muzzleHeight = kCharacterMuzzleHeight;
	weapon->bulletLayer = GameLayer::kEnemyBullet;
	weapon->targetLayerMask = GameLayer::ToMask(GameLayer::kPlayer);
	enemy->AddComponent(weapon);

	enemy->AddComponent(new Enemy(time, weapon, target, noiseSeed));
	enemy->AddComponent(new Health(kEnemyInitHP));
}

/// <summary>
/// スプライトを1枚だけ持つ物を置く。位置と大きさは持ち主のコンポーネントが毎フレーム決める。
/// </summary>
static SpriteRenderer* CreateHudSprite(Scene* scene, MeshHandle quad, TextureHandle texture, int sortingOrder) {
	GameObject* gameObject = scene->CreateGameObject();
	SpriteRenderer* sprite = new SpriteRenderer(quad, texture);
	sprite->sortingOrder = sortingOrder;
	gameObject->AddComponent(sprite);
	return sprite;
}

/// <summary>
/// 照準と残りの弾のバーを置く。カメラが動いた後の位置を使うので、カメラの後に作る。
/// </summary>
static void CreateCrosshairHud(Scene* scene, IAssetLibrary* assets, MeshHandle quad, PlayerController* player, Weapon* weapon, Recoil* recoil, const WorldTransform* camera) {
	SpriteRenderer* ammoBack = CreateHudSprite(scene, quad, assets->GetWhiteTexture(), 0);
	SpriteRenderer* ammoFill = CreateHudSprite(scene, quad, assets->GetWhiteTexture(), 1);
	SpriteRenderer* aimingRing = CreateHudSprite(scene, quad, assets->LoadTexture(kCrosshairAimingRingPath), 2);
	SpriteRenderer* hipRing = CreateHudSprite(scene, quad, assets->LoadTexture(kCrosshairHipRingPath), 2);
	SpriteRenderer* dot = CreateHudSprite(scene, quad, assets->LoadTexture(kCrosshairDotPath), 3);

	GameObject* hud = scene->CreateGameObject();
	hud->AddComponent(new CrosshairHud(player, weapon, recoil, camera, dot, aimingRing, hipRing, ammoBack, ammoFill));
}

/// <summary>
/// ゲームの物を最初の状態で置き、リトライのたびに呼び直す。
/// </summary>
static void PlaceGameObjects(Scene* scene, IAssetLibrary* assets, IInputActions* inputActions, ITime* time, IWindow* window, const SharedMeshes& meshes) {
	// 2回目からは読み込み済みの物が返る。
	const ModelHandles playerModel = assets->LoadModel(kPlayerModelPath);
	ModelHandles enemyModels[std::size(kEnemyModelPaths)];
	for (size_t i = 0; i < std::size(kEnemyModelPaths); i++) {
		enemyModels[i] = assets->LoadModel(kEnemyModelPaths[i]);
	}

	CreateLight(scene);
	CreateFloor(scene, assets, meshes.floor);

	GameObject* player = scene->CreateGameObject();
	player->SetLayer(GameLayer::kPlayer);
	player->GetTransform().translation_ = {0.0f, 0.0f, -1.0f};
	player->GetTransform().scale_ = {kCharacterModelScale, kCharacterModelScale, kCharacterModelScale};
	player->AddComponent(new MeshRenderer(playerModel.mesh, playerModel.texture));

	BoxColliderComponent* playerCollider = new BoxColliderComponent();
	playerCollider->SetCenter(kCharacterColliderCenter);
	playerCollider->SetSize(kCharacterColliderSize);
	playerCollider->SetCollisionMask(GameLayer::ToMask(GameLayer::kEnemyBullet));
	player->AddComponent(playerCollider);

	Health* playerHealth = new Health(kPlayerInitHP);
	player->AddComponent(playerHealth);

	Weapon* weapon = new Weapon(scene, time, assets->GetCubeMesh(), assets->GetWhiteTexture());
	weapon->interval = kPlayerFireInterval;
	weapon->bulletSpeed = kPlayerBulletSpeed;
	weapon->bulletDamage = kBulletDamage;
	weapon->magazineSize = kPlayerMagazineSize;
	weapon->reloadSeconds = kPlayerReloadSeconds;
	weapon->muzzleHeight = kCharacterMuzzleHeight;
	weapon->bulletLayer = GameLayer::kPlayerBullet;
	weapon->targetLayerMask = GameLayer::ToMask(GameLayer::kEnemy);
	player->AddComponent(weapon);

	AimSpread* spread = new AimSpread(time);
	player->AddComponent(spread);

	Recoil* recoil = new Recoil(time);
	player->AddComponent(recoil);

	// 自機はカメラの行列でマウスの点を求めるので、カメラの部品だけ先に作る。
	Camera* cameraComponent = new Camera();
	PlayerController* playerController = new PlayerController(inputActions, time, window, cameraComponent, weapon, spread, recoil);
	player->AddComponent(playerController);

	// Updateは作った順なので、自機の後に作って追わせる。
	GameObject* camera = scene->CreateGameObject();
	camera->GetTransform().rotation_ = {std::numbers::pi_v<float> * 0.5f, 0.0f, 0.0f};
	camera->AddComponent(cameraComponent);
	AimCamera* aimCamera = new AimCamera(inputActions, time, window, playerController, recoil);
	aimCamera->offset = kCameraOffset;
	camera->AddComponent(aimCamera);

	CreateCrosshairHud(scene, assets, meshes.spriteQuad, playerController, weapon, recoil, &camera->GetTransform());

	// 敵は狙う相手として自機を受け取るので、自機の後に作る。
	CreateEnemy(scene, assets, time, enemyModels[0], {-2.5f, 0.0f, 4.0f}, player, 0.0f);
	CreateEnemy(scene, assets, time, enemyModels[1], {0.0f, 0.0f, 4.0f}, player, -10.0f);
	CreateEnemy(scene, assets, time, enemyModels[2], {2.5f, 0.0f, 4.0f}, player, 10.0f);

	GameObject* gameRule = scene->CreateGameObject();
	gameRule->AddComponent(new GameRule(scene, inputActions, playerHealth, [scene, assets, inputActions, time, window, meshes]() {
		// 印を付けた物はフレームの終わりに消え、置き直した物が次のフレームから動く。
		for (GameObject* gameObject : scene->GetGameObjects()) {
			gameObject->Destroy();
		}
		PlaceGameObjects(scene, assets, inputActions, time, window, meshes);
	}));
}

void BuildGameScene(Scene* scene, IAssetLibrary* assets, IInputActions* inputActions, ITime* time, IWindow* window) {
	// 置き直すたびに登録すると割り当てが重なるので、アクションの登録は1回だけにする。
	PlayerController::RegisterActions(inputActions);
	GameRule::RegisterActions(inputActions);

	SharedMeshes meshes;
	meshes.floor = assets->AddMesh(MakeTiledBoxMesh({kFloorSize, kFloorThickness, kFloorSize}, kFloorTileSize));
	meshes.spriteQuad = assets->AddMesh(MakeSpriteQuad({1.0f, 1.0f}, {0.5f, 0.5f}, false, false));
	PlaceGameObjects(scene, assets, inputActions, time, window, meshes);
}
