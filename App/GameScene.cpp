#include "GameScene.h"

#include "Core/Math/Matrix4x4.h"
#include "Game/AimCamera.h"
#include "Game/AimSpread.h"
#include "Game/CharacterAnimation.h"
#include "Game/CrosshairHud.h"
#include "Game/Enemy.h"
#include "Game/GameLayers.h"
#include "Game/GameRule.h"
#include "Game/Health.h"
#include "Game/HiddenOutsideVision.h"
#include "Game/PlayerController.h"
#include "Game/PlayerVision.h"
#include "Game/Recoil.h"
#include "Game/TiledBoxMesh.h"
#include "Game/Weapon.h"
#include "Physics/ColliderComponent.h"
#include "Physics/RigidbodyComponent.h"
#include "Renderer/Animator.h"
#include "Renderer/Camera.h"
#include "Renderer/DirectionalLight.h"
#include "Renderer/MeshRenderer.h"
#include "Renderer/SkinnedMeshRenderer.h"
#include "Renderer/SpriteRenderer.h"

#include <array>
#include <memory>
#include <numbers>

using namespace KujataEngine;

GameScene::GameScene(Scene* scene, IAssetLibrary* assets, IInputActions* inputActions, ITime* time, IWindow* window, ILineRenderer* lineRenderer, IPhysicsQuery* physicsQuery) {
	scene_ = scene;
	assets_ = assets;
	inputActions_ = inputActions;
	time_ = time;
	window_ = window;
	lineRenderer_ = lineRenderer;
	physicsQuery_ = physicsQuery;
}

void GameScene::Build() {
	// 置き直すたびに登録すると割り当てが重なるので、アクションの登録は1回だけにする。
	PlayerController::RegisterActions(inputActions_);
	GameRule::RegisterActions(inputActions_);

	// マウスの位置は照準の画像で見せるので、OSのカーソルは隠す。
	window_->SetCursorVisible(false);

	floorMesh_ = assets_->AddMesh(TiledBoxMesh::Create({floorSize, floorThickness, floorSize}, floorTileSize));
	PlaceGameObjects();
}

void GameScene::PlaceGameObjects() {
	CreateLight();
	CreateFloor();
	for (int i = 0; i < kWallCount; i++) {
		CreateWall(kWallPositions[i], kWallSizes[i]);
	}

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

void GameScene::CreateWall(const Vector3& position, const Vector3& size) {
	GameObject* wall = scene_->CreateGameObject();
	wall->SetLayer(GameLayer::kWall);
	wall->GetTransform().translation_ = position;
	wall->GetTransform().scale_ = size;

	MeshRenderer* renderer = wall->AddComponent<MeshRenderer>(assets_->GetCubeMesh(), assets_->GetWhiteTexture());
	renderer->tint = wallTint;

	// 動かない物なのでRigidbodyは付けず、当たった相手だけが押し出される。
	wall->AddComponent<BoxColliderComponent>();
}

Animator* GameScene::AddAnimatedModel(GameObject* gameObject, const ModelHandles& model) {
	SkinnedMeshRenderer* renderer = gameObject->AddComponent<SkinnedMeshRenderer>(model.mesh, model.texture);
	return gameObject->AddComponent<Animator>(time_, assets_, model.skeleton, renderer);
}

GameObject* GameScene::CreatePlayer() {
	const ModelHandles model = assets_->LoadModel(kPlayerModelPath);

	GameObject* player = scene_->CreateGameObject();
	player->SetLayer(GameLayer::kPlayer);
	player->GetTransform().translation_ = kPlayerPosition;
	player->GetTransform().scale_ = {characterModelScale, characterModelScale, characterModelScale};
	Animator* animator = AddAnimatedModel(player, model);

	BoxColliderComponent* collider = player->AddComponent<BoxColliderComponent>();
	collider->SetCenter(kCharacterColliderCenter);
	collider->SetSize(kCharacterColliderSize);
	collider->SetCollisionMask(GameLayer::ToMask(GameLayer::kEnemyBullet) | GameLayer::ToMask(GameLayer::kWall));

	// 壁から押し出されるようにRigidbodyを付け、床に当たり判定がないので重力は切る。
	RigidbodyComponent* rigidbody = player->AddComponent<RigidbodyComponent>();
	rigidbody->SetGravityScale(0.0f);

	player->AddComponent<Health>(playerInitHP);

	Weapon* weapon = player->AddComponent<Weapon>(scene_, time_, lineRenderer_, assets_->GetCubeMesh(), assets_->GetWhiteTexture());
	weapon->interval = playerFireInterval;
	weapon->bulletSpeed = playerBulletSpeed;
	weapon->bulletDamage = playerBulletDamage;
	weapon->magazineSize = playerMagazineSize;
	weapon->reloadSeconds = playerReloadSeconds;
	weapon->muzzleHeight = characterMuzzleHeight;
	weapon->bulletLayer = GameLayer::kPlayerBullet;
	weapon->targetLayerMask = GameLayer::ToMask(GameLayer::kEnemy) | GameLayer::ToMask(GameLayer::kWall);

	AimSpread* spread = player->AddComponent<AimSpread>(time_);
	Recoil* recoil = player->AddComponent<Recoil>(time_);

	// Updateは作った順なので、カメラの物は自機の後に作って追わせる。自機はカメラの行列でマウスの点を求めるので、カメラの部品を先に付ける。
	GameObject* camera = scene_->CreateGameObject();
	camera->GetTransform().rotation_ = {std::numbers::pi_v<float> * 0.5f, 0.0f, 0.0f};
	Camera* cameraComponent = camera->AddComponent<Camera>();

	PlayerController* controller = player->AddComponent<PlayerController>(inputActions_, time_, window_, cameraComponent, weapon, spread, recoil);

	// 動いた後の位置と状態でアニメーションを選ぶように、PlayerControllerの後に付ける。
	player->AddComponent<CharacterAnimation>(time_, animator, controller, recoil);

	// 向きが決まった後で視界を出すように、PlayerControllerの後に付ける。
	player->AddComponent<PlayerVision>(physicsQuery_, lineRenderer_, GameLayer::ToMask(GameLayer::kWall));

	AimCamera* aimCamera = camera->AddComponent<AimCamera>(inputActions_, time_, window_, controller, recoil);
	aimCamera->offset = cameraOffset;

	CreateCrosshairHud(controller, weapon, recoil, cameraComponent);
	return player;
}

void GameScene::CreateEnemy(const ModelHandles& model, const Vector3& position, GameObject* target, float noiseSeed) {
	GameObject* enemy = scene_->CreateGameObject();
	enemy->SetLayer(GameLayer::kEnemy);
	enemy->GetTransform().translation_ = position;
	enemy->GetTransform().scale_ = {characterModelScale, characterModelScale, characterModelScale};
	Animator* animator = AddAnimatedModel(enemy, model);

	BoxColliderComponent* collider = enemy->AddComponent<BoxColliderComponent>();
	collider->SetCenter(kCharacterColliderCenter);
	collider->SetSize(kCharacterColliderSize);
	collider->SetCollisionMask(GameLayer::ToMask(GameLayer::kPlayerBullet) | GameLayer::ToMask(GameLayer::kEnemy) | GameLayer::ToMask(GameLayer::kWall));

	// 敵どうしが重ならないように押し出させ、床に当たり判定がないので重力は切る。
	RigidbodyComponent* rigidbody = enemy->AddComponent<RigidbodyComponent>();
	rigidbody->SetGravityScale(0.0f);

	Weapon* weapon = enemy->AddComponent<Weapon>(scene_, time_, lineRenderer_, assets_->GetCubeMesh(), assets_->GetWhiteTexture());
	weapon->interval = enemyFireInterval;
	weapon->bulletSpeed = enemyBulletSpeed;
	weapon->bulletDamage = enemyBulletDamage;
	weapon->bulletTint = enemyBulletTint;
	weapon->muzzleDistance = enemyMuzzleDistance;
	weapon->muzzleHeight = characterMuzzleHeight;
	weapon->bulletLayer = GameLayer::kEnemyBullet;
	weapon->targetLayerMask = GameLayer::ToMask(GameLayer::kPlayer) | GameLayer::ToMask(GameLayer::kWall);

	enemy->AddComponent<Enemy>(time_, weapon, target, noiseSeed);
	enemy->AddComponent<CharacterAnimation>(time_, animator, nullptr, nullptr);
	enemy->AddComponent<Health>(enemyInitHP);
	enemy->AddComponent<HiddenOutsideVision>(target->GetComponent<PlayerVision>(), collider, enemy->GetComponent<SkinnedMeshRenderer>());
}

SpriteRenderer* GameScene::CreateHudSprite(TextureHandle texture, int sortingOrder) {
	GameObject* gameObject = scene_->CreateGameObject();
	SpriteRenderer* sprite = gameObject->AddComponent<SpriteRenderer>(texture);
	sprite->sortingOrder = sortingOrder;
	return sprite;
}

void GameScene::CreateCrosshairHud(PlayerController* player, Weapon* weapon, Recoil* recoil, const Camera* camera) {
	SpriteRenderer* ammoBack = CreateHudSprite(assets_->GetWhiteTexture(), 0);
	SpriteRenderer* ammoFill = CreateHudSprite(assets_->GetWhiteTexture(), 1);
	std::array<SpriteRenderer*, CrosshairHud::kTickCount> ticks = {};
	for (SpriteRenderer*& tick : ticks) {
		tick = CreateHudSprite(assets_->GetWhiteTexture(), 2);
	}
	SpriteRenderer* dot = CreateHudSprite(assets_->GetWhiteTexture(), 2);

	GameObject* hud = scene_->CreateGameObject();
	hud->AddComponent<CrosshairHud>(player, weapon, recoil, camera, window_, time_, ticks, dot, ammoBack, ammoFill);
}
 