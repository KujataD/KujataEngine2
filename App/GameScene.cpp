#include "GameScene.h"

#include "Core/Math/Matrix4x4.h"
#include "Game/Enemy.h"
#include "Game/GameLayers.h"
#include "Game/GameRule.h"
#include "Game/Health.h"
#include "Game/MovementFollower.h"
#include "Game/PlayerController.h"
#include "Game/Weapon.h"
#include "Physics/ColliderComponent.h"
#include "Physics/RigidbodyComponent.h"
#include "Renderer/Camera.h"
#include "Renderer/DirectionalLight.h"
#include "Renderer/MeshRenderer.h"

#include <numbers>

using namespace KujataEngine;

void GameScene::Build(Scene* scene, IAssetLibrary* assets, IInputActions* inputActions) {
	scene_ = scene;
	assets_ = assets;

	// 置き直すたびに登録すると割り当てが重なるので、アクションの登録は1回だけにする。
	PlayerController::RegisterActions(inputActions);
	GameRule::RegisterActions(inputActions);

	PlaceGameObjects();
}

void GameScene::PlaceGameObjects() {
	const ModelHandles tori = assets_->LoadModel("Models/tori/tori.obj");

	CreateLight();
	CreateFloor();

	GameObject* player = scene_->CreateGameObject();
	player->SetLayer(GameLayer::kPlayer);
	player->GetTransform().translation_ = {0.0f, 0.5f, -1.0f};
	player->GetTransform().scale_ = {0.4f, 0.4f, 0.4f};
	player->AddComponent(new MeshRenderer(tori.mesh, tori.texture));

	BoxColliderComponent* playerCollider = new BoxColliderComponent();
	playerCollider->SetCollisionMask(GameLayer::ToMask(GameLayer::kEnemyBullet));
	player->AddComponent(playerCollider);

	Health* playerHealth = new Health(playerInitHP);
	player->AddComponent(playerHealth);

	// Updateは作った順なので、自機の後に作って追わせる。
	GameObject* camera = scene_->CreateGameObject();
	camera->GetTransform().translation_ = player->GetTransform().translation_ + cameraOffset;
	camera->GetTransform().rotation_ = {std::numbers::pi_v<float> * 0.5f, 0.0f, 0.0f};
	Camera* cameraComponent = new Camera();
	camera->AddComponent(cameraComponent);
	camera->AddComponent(new MovementFollower(&player->GetTransform()));

	Weapon* weapon = new Weapon(assets_->GetCubeMesh(), assets_->GetWhiteTexture());
	weapon->bulletDamage = bulletDamage;
	weapon->fireSound = assets_->LoadSound("Sounds/Shot.mp3");
	weapon->bulletLayer = GameLayer::kPlayerBullet;
	weapon->targetLayerMask = GameLayer::ToMask(GameLayer::kEnemy);
	player->AddComponent(weapon);

	player->AddComponent(new PlayerController(cameraComponent, weapon));

	// 敵は狙う相手として自機を受け取るので、自機の後に作る。
	CreateEnemy({-2.5f, 0.5f, 4.0f}, player, 0.0f);
	CreateEnemy({0.0f, 0.5f, 4.0f}, player, -10.0f);
	CreateEnemy({2.5f, 0.5f, 4.0f}, player, 10.0f);

	GameObject* gameRule = scene_->CreateGameObject();
	gameRule->AddComponent(new GameRule(playerHealth, [this]() {
		Retry();
	}));
}

void GameScene::Retry() {
	// 印を付けた物はフレームの終わりに消え、置き直した物が次のフレームから動く。
	for (GameObject* gameObject : scene_->GetGameObjects()) {
		gameObject->Destroy();
	}
	PlaceGameObjects();
}

void GameScene::CreateLight() {
	GameObject* light = scene_->CreateGameObject();
	light->GetTransform().rotation_ = {0.9f, -0.5f, 0.0f};
	light->AddComponent(new DirectionalLight());
}

void GameScene::CreateFloor() {
	GameObject* floor = scene_->CreateGameObject();
	floor->GetTransform().translation_ = {0.0f, -floorThickness * 0.5f, 0.0f};
	floor->GetTransform().scale_ = {floorSize, floorThickness, floorSize};
	floor->AddComponent(new MeshRenderer(assets_->GetCubeMesh(), assets_->GetWhiteTexture()));
}

void GameScene::CreateEnemy(const Vector3& position, GameObject* target, float noiseSeed) {
	GameObject* enemy = scene_->CreateGameObject();
	enemy->SetLayer(GameLayer::kEnemy);
	enemy->GetTransform().translation_ = position;
	enemy->AddComponent(new MeshRenderer(assets_->GetCubeMesh(), assets_->LoadTexture("Textures/uvChecker.png")));

	BoxColliderComponent* collider = new BoxColliderComponent();
	collider->SetCollisionMask(GameLayer::ToMask(GameLayer::kPlayerBullet) | GameLayer::ToMask(GameLayer::kEnemy));
	enemy->AddComponent(collider);

	// 敵どうしが重ならないように押し出させ、床に当たり判定がないので重力は切る。
	RigidbodyComponent* rigidbody = new RigidbodyComponent();
	rigidbody->SetGravityScale(0.0f);
	enemy->AddComponent(rigidbody);

	Weapon* weapon = new Weapon(assets_->GetCubeMesh(), assets_->GetWhiteTexture());
	weapon->interval = enemyFireInterval;
	weapon->bulletSpeed = enemyBulletSpeed;
	weapon->bulletDamage = enemyBulletDamage;
	weapon->bulletTint = enemyBulletTint;
	weapon->muzzleDistance = enemyMuzzleDistance;
	weapon->bulletLayer = GameLayer::kEnemyBullet;
	weapon->targetLayerMask = GameLayer::ToMask(GameLayer::kPlayer);
	enemy->AddComponent(weapon);

	enemy->AddComponent(new Enemy(weapon, target, noiseSeed));
	enemy->AddComponent(new Health(enemyInitHP));
}
