#include "GameScene.h"

#include "Core/Math/Matrix4x4.h"
#include "Game/AimCamera.h"
#include "Game/AmmoHud.h"
#include "Game/AimSpread.h"
#include "Game/CharacterAnimation.h"
#include "Game/CrosshairHud.h"
#include "Game/Enemy.h"
#include "Game/GameLayers.h"
#include "Game/GameRule.h"
#include "Game/Health.h"
#include "Game/HealthHud.h"
#include "Game/HeldModelRenderer.h"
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
#include <numbers>
#include <vector>

using namespace KujataEngine;

void GameScene::Setup(IAssetLibrary* assets, IInputActions* inputActions, IWindow* window) {
	assets_ = assets;
	window_ = window;

	// GPUへの転送は起動のときの1回だけなので、Buildではなくここで読み、コードで作るメッシュもここで足す。
	playerModel_ = assets->LoadModel(kPlayerModelPath);
	for (int i = 0; i < kEnemyCount; i++) {
		enemyModels_[i] = assets->LoadModel(kEnemyModelPaths[i]);
	}
	playerGunModel_ = assets->LoadModel(playerSettings.gun.path);
	enemyGunModel_ = assets->LoadModel(enemySettings.gun.path);
	floorTexture_ = assets->LoadTexture(kFloorTexturePath);
	ammoTexture_ = assets->LoadTexture(kAmmoTexturePath);
	floorMesh_ = assets->AddMesh(TiledBoxMesh::Create({floorSize, floorThickness, floorSize}, floorTileSize));
	fireSound_ = assets->LoadSound(kFireSoundPath);
	reloadStartSound_ = assets->LoadSound(kReloadStartSoundPath);
	reloadMidSound_ = assets->LoadSound(kReloadMidSoundPath);
	reloadEndSound_ = assets->LoadSound(kReloadEndSoundPath);

	// 組み直すたびに登録すると割り当てが重なるので、アクションの登録は1回だけにする。
	PlayerController::RegisterActions(inputActions);
	GameRule::RegisterActions(inputActions);
}

void GameScene::Build(Scene* scene) {
	scene_ = scene;

	// マウスの位置は照準の画像で見せるので、OSのカーソルは隠す。
	window_->SetCursorVisible(false);

	CreateLight();
	CreateFloor();
	// 壁を置くとマス目にも書き込むので、先にマス目を作り直す。
	navGrid_.Reset(floorSize, navCellSize);
	for (int i = 0; i < kWallCount; i++) {
		CreateWall(kWallPositions[i], kWallSizes[i]);
	}

	GameObject* player = CreatePlayer();

	// 敵は狙う相手として自機を受け取るので、自機の後に作る。
	for (int i = 0; i < kEnemyCount; i++) {
		CreateEnemy(enemyModels_[i], kEnemyPositions[i], player, kEnemyNoiseSeeds[i]);
	}

	GameObject* gameRule = scene_->CreateGameObject();
	gameRule->AddComponent<GameRule>(player->GetComponent<Health>());
}

void GameScene::CreateLight() {
	GameObject* light = scene_->CreateGameObject();
	light->GetTransform().rotation_ = {0.9f, -0.5f, 0.0f};
	light->AddComponent<DirectionalLight>();
}

void GameScene::CreateFloor() {
	GameObject* floor = scene_->CreateGameObject();
	floor->GetTransform().translation_ = {0.0f, -floorThickness * 0.5f, 0.0f};
	floor->AddComponent<MeshRenderer>(floorMesh_, floorTexture_);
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

	// 敵の横幅の半分だけ太らせて、道順が壁の角をかすめないようにする。
	navGrid_.Block(position, size, enemySettings.colliderSize.x * 0.5f * characterModelScale);
}

Animator* GameScene::AddAnimatedModel(GameObject* gameObject, const ModelHandles& model) {
	SkinnedMeshRenderer* renderer = gameObject->AddComponent<SkinnedMeshRenderer>(model.mesh, model.texture);
	return gameObject->AddComponent<Animator>(model.skeleton, renderer);
}

GameObject* GameScene::CreatePlayer() {
	GameObject* player = scene_->CreateGameObject();
	player->SetLayer(GameLayer::kPlayer);
	player->GetTransform().translation_ = kPlayerPosition;
	player->GetTransform().scale_ = {characterModelScale, characterModelScale, characterModelScale};
	Animator* animator = AddAnimatedModel(player, playerModel_);

	BoxColliderComponent* collider = player->AddComponent<BoxColliderComponent>();
	collider->SetCenter(playerSettings.colliderCenter);
	collider->SetSize(playerSettings.colliderSize);
	collider->SetCollisionMask(GameLayer::ToMask(GameLayer::kEnemyBullet) | GameLayer::ToMask(GameLayer::kWall));

	// 壁から押し出されるようにRigidbodyを付け、床に当たり判定がないので重力は切る。
	RigidbodyComponent* rigidbody = player->AddComponent<RigidbodyComponent>();
	rigidbody->SetGravityScale(0.0f);

	Health* health = player->AddComponent<Health>(playerSettings.hp);

	Weapon* weapon = player->AddComponent<Weapon>(assets_->GetCubeMesh(), assets_->GetWhiteTexture());
	weapon->interval = playerSettings.fireInterval;
	weapon->bulletSpeed = playerSettings.bulletSpeed;
	weapon->bulletDamage = playerSettings.bulletDamage;
	weapon->magazineSize = playerSettings.magazineSize;
	weapon->reloadSeconds = playerSettings.reloadSeconds;
	weapon->fireSound = fireSound_;
	weapon->reloadStartSound = reloadStartSound_;
	weapon->reloadMidSound = reloadMidSound_;
	weapon->reloadEndSound = reloadEndSound_;
	weapon->bulletLayer = GameLayer::kPlayerBullet;
	weapon->targetLayerMask = GameLayer::ToMask(GameLayer::kEnemy) | GameLayer::ToMask(GameLayer::kWall);

	AimSpread* spread = player->AddComponent<AimSpread>();
	Recoil* recoil = player->AddComponent<Recoil>();

	// 撃ち続けている扱いが次の弾まで続くように、弾の間隔より長くする。
	recoil->firingSeconds = playerSettings.fireInterval + kFiringMarginSeconds;

	HeldModelRenderer* held = player->AddComponent<HeldModelRenderer>(animator);
	held->SetModel(playerGunModel_, playerSettings.gun);
	weapon->gun = held;

	// Updateは作った順なので、カメラの物は自機の後に作って追わせる。自機はカメラの行列でマウスの点を求めるので、カメラの部品を先に付ける。
	GameObject* camera = scene_->CreateGameObject();
	camera->GetTransform().rotation_ = {std::numbers::pi_v<float> * 0.5f, 0.0f, 0.0f};
	Camera* cameraComponent = camera->AddComponent<Camera>();

	PlayerController* controller = player->AddComponent<PlayerController>(cameraComponent, weapon, spread, recoil);
	controller->moveSpeed = playerSettings.moveSpeed;
	controller->aimingSpeedScale = playerSettings.aimingSpeedScale;
	controller->sprintSpeedScale = playerSettings.sprintSpeedScale;

	// 動いた後の位置と状態でアニメーションを選ぶように、PlayerControllerの後に付ける。
	player->AddComponent<CharacterAnimation>(animator, controller, recoil);

	// 向きが決まった後で視界を出すように、PlayerControllerの後に付ける。
	player->AddComponent<PlayerVision>(GameLayer::ToMask(GameLayer::kWall));

	AimCamera* aimCamera = camera->AddComponent<AimCamera>(controller, recoil);
	aimCamera->offset = cameraOffset;

	CreateCrosshairHud(controller, weapon, recoil, cameraComponent);
	CreateAmmoHud(weapon);
	CreateHealthHud(health);
	return player;
}

void GameScene::CreateEnemy(const ModelHandles& model, const Vector3& position, GameObject* target, float noiseSeed) {
	GameObject* enemy = scene_->CreateGameObject();
	enemy->SetLayer(GameLayer::kEnemy);
	enemy->GetTransform().translation_ = position;
	enemy->GetTransform().scale_ = {characterModelScale, characterModelScale, characterModelScale};
	Animator* animator = AddAnimatedModel(enemy, model);

	BoxColliderComponent* collider = enemy->AddComponent<BoxColliderComponent>();
	collider->SetCenter(enemySettings.colliderCenter);
	collider->SetSize(enemySettings.colliderSize);
	collider->SetCollisionMask(GameLayer::ToMask(GameLayer::kPlayerBullet) | GameLayer::ToMask(GameLayer::kEnemy) | GameLayer::ToMask(GameLayer::kWall));

	// 敵どうしが重ならないように押し出させ、床に当たり判定がないので重力は切る。
	RigidbodyComponent* rigidbody = enemy->AddComponent<RigidbodyComponent>();
	rigidbody->SetGravityScale(0.0f);

	Weapon* weapon = enemy->AddComponent<Weapon>(assets_->GetCubeMesh(), assets_->GetWhiteTexture());
	weapon->interval = enemySettings.fireInterval;
	weapon->bulletSpeed = enemySettings.bulletSpeed;
	weapon->bulletDamage = enemySettings.bulletDamage;
	weapon->bulletTint = enemySettings.bulletTint;
	weapon->fireSound = fireSound_;
	weapon->bulletLayer = GameLayer::kEnemyBullet;
	weapon->targetLayerMask = GameLayer::ToMask(GameLayer::kPlayer) | GameLayer::ToMask(GameLayer::kWall);

	Enemy* behavior = enemy->AddComponent<Enemy>(weapon, target, &navGrid_, noiseSeed);
	behavior->repathSeconds = enemySettings.repathSeconds;
	behavior->sightLayerMask = GameLayer::ToMask(GameLayer::kWall);
	behavior->chaseSpeed = enemySettings.chaseSpeed;
	behavior->keepDistance = enemySettings.keepDistance;
	behavior->resumeMargin = enemySettings.resumeMargin;
	behavior->wanderSpeed = enemySettings.wanderSpeed;
	behavior->wanderFrequency = enemySettings.wanderFrequency;
	behavior->corpseSeconds = enemySettings.corpseSeconds;
	enemy->AddComponent<CharacterAnimation>(animator, nullptr, nullptr);
	enemy->AddComponent<Health>(enemySettings.hp);
	enemy->AddComponent<HiddenOutsideVision>(target->GetComponent<PlayerVision>(), collider, enemy->GetComponent<SkinnedMeshRenderer>());

	// 銃も、体と一緒に視界の外では描かない。
	HeldModelRenderer* held = enemy->AddComponent<HeldModelRenderer>(animator);
	held->SetModel(enemyGunModel_, enemySettings.gun);
	weapon->gun = held;
	enemy->AddComponent<HiddenOutsideVision>(target->GetComponent<PlayerVision>(), collider, held);
}

SpriteRenderer* GameScene::CreateHudSprite(TextureHandle texture, int sortingOrder) {
	GameObject* gameObject = scene_->CreateGameObject();
	SpriteRenderer* sprite = gameObject->AddComponent<SpriteRenderer>(texture);
	sprite->sortingOrder = sortingOrder;
	return sprite;
}

void GameScene::CreateCrosshairHud(PlayerController* player, Weapon* weapon, Recoil* recoil, const Camera* camera) {
	std::array<SpriteRenderer*, CrosshairHud::kTickCount> ticks = {};
	for (SpriteRenderer*& tick : ticks) {
		tick = CreateHudSprite(assets_->GetWhiteTexture(), 2);
	}
	SpriteRenderer* dot = CreateHudSprite(assets_->GetWhiteTexture(), 2);

	GameObject* hud = scene_->CreateGameObject();
	hud->AddComponent<CrosshairHud>(player, weapon, recoil, camera, ticks, dot);
}

void GameScene::CreateAmmoHud(const Weapon* weapon) {
	std::vector<SpriteRenderer*> bullets;
	for (int i = 0; i < weapon->magazineSize; i++) {
		bullets.push_back(CreateHudSprite(ammoTexture_, 0));
	}

	GameObject* hud = scene_->CreateGameObject();
	hud->AddComponent<AmmoHud>(weapon, bullets);
}

void GameScene::CreateHealthHud(const Health* health) {
	SpriteRenderer* back = CreateHudSprite(assets_->GetWhiteTexture(), 0);
	SpriteRenderer* fill = CreateHudSprite(assets_->GetWhiteTexture(), 1);

	GameObject* hud = scene_->CreateGameObject();
	hud->AddComponent<HealthHud>(health, back, fill);
}
