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

#include <memory>
#include <numbers>

using namespace KujataEngine;

GameScene::GameScene(Scene* scene, IAssetLibrary* assets, IInputActions* inputActions, ITime* time, IWindow* window) {
	scene_ = scene;
	assets_ = assets;
	inputActions_ = inputActions;
	time_ = time;
	window_ = window;
}

void GameScene::Build() {
	// 置き直すたびに登録すると割り当てが重なるので、アクションの登録は1回だけにする。
	PlayerController::RegisterActions(inputActions_);
	GameRule::RegisterActions(inputActions_);

	floorMesh_ = assets_->AddMesh(TiledBoxMesh::Create({floorSize, floorThickness, floorSize}, floorTileSize));
	spriteQuad_ = assets_->AddMesh(MakeSpriteQuad({1.0f, 1.0f}, {0.5f, 0.5f}, false, false));
	PlaceGameObjects();
}

void GameScene::PlaceGameObjects() {
	CreateLight();
	CreateFloor();

	GameObject* player = CreatePlayer();

	// 敵は狙う相手として自機を受け取るので、自機の後に作る。2回目からは読み込み済みのモデルが返る。
	for (int i = 0; i < kEnemyCount; i++) {
		CreateEnemy(assets_->LoadModel(kEnemyModelPaths[i]), kEnemyPositions[i], player, kEnemyNoiseSeeds[i]);
	}

	GameObject* gameRule = scene_->CreateGameObject();
	gameRule->AddComponent<GameRule>(scene_, inputActions_, player->GetComponent<Health>(), [this]() { Retry(); });
}

void GameScene::Retry() {
	// 印を付けた物はフレームの終わりに消え、置き直した物が次のフレームから動く。
	for (const std::unique_ptr<GameObject>& gameObject : scene_->GetGameObjects()) {
		gameObject->Destroy();
	}
	PlaceGameObjects();
}

void GameScene::CreateLight() {
	GameObject* light = scene_->CreateGameObject();
	light->GetTransform().rotation_ = {0.9f, -0.5f, 0.0f};
	light->AddComponent<DirectionalLight>();
}

void GameScene::CreateFloor() {
	GameObject* floor = scene_->CreateGameObject();
	floor->GetTransform().translation_ = {0.0f, -floorThickness * 0.5f, 0.0f};
	floor->AddComponent<MeshRenderer>(floorMesh_, assets_->LoadTexture(kFloorTexturePath));
}

GameObject* GameScene::CreatePlayer() {
	const ModelHandles model = assets_->LoadModel(kPlayerModelPath);

	GameObject* player = scene_->CreateGameObject();
	player->SetLayer(GameLayer::kPlayer);
	player->GetTransform().translation_ = kPlayerPosition;
	player->GetTransform().scale_ = {characterModelScale, characterModelScale, characterModelScale};
	player->AddComponent<MeshRenderer>(model.mesh, model.texture);

	BoxColliderComponent* collider = player->AddComponent<BoxColliderComponent>();
	collider->SetCenter(kCharacterColliderCenter);
	collider->SetSize(kCharacterColliderSize);
	collider->SetCollisionMask(GameLayer::ToMask(GameLayer::kEnemyBullet));

	player->AddComponent<Health>(playerInitHP);

	Weapon* weapon = player->AddComponent<Weapon>(scene_, time_, assets_->GetCubeMesh(), assets_->GetWhiteTexture());
	weapon->interval = playerFireInterval;
	weapon->bulletSpeed = playerBulletSpeed;
	weapon->bulletDamage = playerBulletDamage;
	weapon->magazineSize = playerMagazineSize;
	weapon->reloadSeconds = playerReloadSeconds;
	weapon->muzzleHeight = characterMuzzleHeight;
	weapon->bulletLayer = GameLayer::kPlayerBullet;
	weapon->targetLayerMask = GameLayer::ToMask(GameLayer::kEnemy);

	AimSpread* spread = player->AddComponent<AimSpread>(time_);
	Recoil* recoil = player->AddComponent<Recoil>(time_);

	// Updateは作った順なので、カメラの物は自機の後に作って追わせる。自機はカメラの行列でマウスの点を求めるので、カメラの部品を先に付ける。
	GameObject* camera = scene_->CreateGameObject();
	camera->GetTransform().rotation_ = {std::numbers::pi_v<float> * 0.5f, 0.0f, 0.0f};
	Camera* cameraComponent = camera->AddComponent<Camera>();

	PlayerController* controller = player->AddComponent<PlayerController>(inputActions_, time_, window_, cameraComponent, weapon, spread, recoil);

	AimCamera* aimCamera = camera->AddComponent<AimCamera>(inputActions_, time_, window_, controller, recoil);
	aimCamera->offset = cameraOffset;

	CreateCrosshairHud(controller, weapon, recoil, &camera->GetTransform());
	return player;
}

void GameScene::CreateEnemy(const ModelHandles& model, const Vector3& position, GameObject* target, float noiseSeed) {
	GameObject* enemy = scene_->CreateGameObject();
	enemy->SetLayer(GameLayer::kEnemy);
	enemy->GetTransform().translation_ = position;
	enemy->GetTransform().scale_ = {characterModelScale, characterModelScale, characterModelScale};
	enemy->AddComponent<MeshRenderer>(model.mesh, model.texture);

	BoxColliderComponent* collider = enemy->AddComponent<BoxColliderComponent>();
	collider->SetCenter(kCharacterColliderCenter);
	collider->SetSize(kCharacterColliderSize);
	collider->SetCollisionMask(GameLayer::ToMask(GameLayer::kPlayerBullet) | GameLayer::ToMask(GameLayer::kEnemy));

	// 敵どうしが重ならないように押し出させ、床に当たり判定がないので重力は切る。
	RigidbodyComponent* rigidbody = enemy->AddComponent<RigidbodyComponent>();
	rigidbody->SetGravityScale(0.0f);

	Weapon* weapon = enemy->AddComponent<Weapon>(scene_, time_, assets_->GetCubeMesh(), assets_->GetWhiteTexture());
	weapon->interval = enemyFireInterval;
	weapon->bulletSpeed = enemyBulletSpeed;
	weapon->bulletDamage = enemyBulletDamage;
	weapon->bulletTint = enemyBulletTint;
	weapon->muzzleDistance = enemyMuzzleDistance;
	weapon->muzzleHeight = characterMuzzleHeight;
	weapon->bulletLayer = GameLayer::kEnemyBullet;
	weapon->targetLayerMask = GameLayer::ToMask(GameLayer::kPlayer);

	enemy->AddComponent<Enemy>(time_, weapon, target, noiseSeed);
	enemy->AddComponent<Health>(enemyInitHP);
}

SpriteRenderer* GameScene::CreateHudSprite(TextureHandle texture, int sortingOrder) {
	GameObject* gameObject = scene_->CreateGameObject();
	SpriteRenderer* sprite = gameObject->AddComponent<SpriteRenderer>(spriteQuad_, texture);
	sprite->sortingOrder = sortingOrder;
	return sprite;
}

void GameScene::CreateCrosshairHud(PlayerController* player, Weapon* weapon, Recoil* recoil, const WorldTransform* camera) {
	SpriteRenderer* ammoBack = CreateHudSprite(assets_->GetWhiteTexture(), 0);
	SpriteRenderer* ammoFill = CreateHudSprite(assets_->GetWhiteTexture(), 1);
	SpriteRenderer* aimingRing = CreateHudSprite(assets_->LoadTexture(kCrosshairAimingRingPath), 2);
	SpriteRenderer* hipRing = CreateHudSprite(assets_->LoadTexture(kCrosshairHipRingPath), 2);
	SpriteRenderer* dot = CreateHudSprite(assets_->LoadTexture(kCrosshairDotPath), 3);

	GameObject* hud = scene_->CreateGameObject();
	hud->AddComponent<CrosshairHud>(player, weapon, recoil, camera, dot, aimingRing, hipRing, ammoBack, ammoFill);
}
