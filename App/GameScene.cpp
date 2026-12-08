#include "GameScene.h"

#include "Game/AimCamera.h"
#include "Game/AimSpread.h"
#include "Game/AmmoHud.h"
#include "Game/BombHud.h"
#include "Game/BombObjective.h"
#include "Game/CharacterAnimation.h"
#include "Game/CrosshairHud.h"
#include "Game/Enemy.h"
#include "Game/EnemyMarker.h"
#include "Game/GameLayers.h"
#include "Game/GameRule.h"
#include "Game/Health.h"
#include "Game/HealthHud.h"
#include "Game/HeldModelRenderer.h"
#include "Game/HiddenOutsideVision.h"
#include "Game/Listening.h"
#include "Game/PlayerController.h"
#include "Game/PlayerVision.h"
#include "Game/Recoil.h"
#include "Game/SettingsFile.h"
#include "Game/SettingsSync.h"
#include "Game/StageRenderer.h"
#include "Game/StealthTakedown.h"
#include "Game/Target.h"
#include "Game/TiledBoxMesh.h"
#include "Game/TuningPanel.h"
#include "Game/TutorialRule.h"
#include "Game/Weapon.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <numbers>
#include <vector>

using namespace KujataEngine;

void GameScene::Setup(IAssetLibrary* assets, IInputActions* inputActions, IWindow* window) {
	assets_ = assets;
	window_ = window;

	// 保存した調整があれば、アセットを使う前に読む。ファイルがなければ、コードの値のまま始める。
	settingsFilePath_ = assets->GetDataDirectory() / kSettingsPath;
	std::string error;
	if (std::filesystem::exists(settingsFilePath_) && !LoadSettings(settingsFilePath_, &playerSettings, &enemySettings, &gameSettings, &error)) {
		printf("調整のファイルを読めないので、コードの値を使います: %s\n", error.c_str());
	}

	// GPUへの転送は起動のときの1回だけなので、Buildではなくここで読み、コードで作るメッシュもここで足す。
	playerModel_ = assets->LoadModel(kPlayerModelPath);
	for (int i = 0; i < kEnemyModelCount; i++) {
		enemyModels_[i] = assets->LoadModel(kEnemyModelPaths[i]);
	}
	wallModel_ = assets->LoadModel(kWallModelPath);
	columnModel_ = assets->LoadModel(kColumnModelPath);
	crateModel_ = assets->LoadModel(kCrateModelPath);
	bombMarkModel_ = assets->LoadModel(kBombMarkModelPath);
	exitMarkModel_ = assets->LoadModel(kExitMarkModelPath);
	exitFlagModel_ = assets->LoadModel(kExitFlagModelPath);
	playerGunModel_ = assets->LoadModel(playerSettings.gun.path);
	enemyGunModel_ = assets->LoadModel(enemySettings.gun.path);
	targetModel_ = assets->LoadModel(kTargetModelPath);
	font_ = &assets->GetFontData(assets->LoadFont(kFontPath));
	floorTexture_ = assets->LoadTexture(kFloorTexturePath);
	ammoTexture_ = assets->LoadTexture(kAmmoTexturePath);
	markerTexture_ = assets->LoadTexture(kMarkerTexturePath);

	// 敵の頭の上に出す、床と平行な1x1の板で、真上から見て上が奥になる。
	MeshData markerData;
	markerData.vertices = {
	    {{-0.5f, 0.0f, 0.5f},  {0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
	    {{0.5f, 0.0f, 0.5f},   {1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
	    {{0.5f, 0.0f, -0.5f},  {1.0f, 1.0f}, {0.0f, 1.0f, 0.0f}},
	    {{-0.5f, 0.0f, -0.5f}, {0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}},
	};
	markerData.indices = {0, 1, 2, 0, 2, 3};
	markerMesh_ = assets->AddMesh(markerData);
	// 作り直しでステージの大きさが変わっても足りるように、一番大きいステージの床を1枚だけ作る。
	const float floorSize = static_cast<float>(StageData::kMaxSize) * StageData::kTileSize;
	floorMesh_ = assets->AddMesh(TiledBoxMesh::Create({floorSize, floorThickness, floorSize}, floorTileSize));
	fireSound_ = assets->LoadSound(kFireSoundPath);
	reloadStartSound_ = assets->LoadSound(kReloadStartSoundPath);
	reloadMidSound_ = assets->LoadSound(kReloadMidSoundPath);
	reloadEndSound_ = assets->LoadSound(kReloadEndSoundPath);

	// 組み直すたびに登録すると割り当てが重なるので、アクションの登録は1回だけにする。
	PlayerController::RegisterActions(inputActions);
	GameRule::RegisterActions(inputActions);
	BombObjective::RegisterActions(inputActions);
	StealthTakedown::RegisterActions(inputActions);
	TutorialRule::RegisterActions(inputActions);
	//Listening::RegisterActions(inputActions);
}

void GameScene::Build(Scene* scene) {
	scene_ = scene;

	// マウスの位置は照準の画像で見せるので、OSのカーソルは隠す。
	window_->SetCursorVisible(false);

	// 書き換えた値がそのフレームのうちに効くように、調整パネルはほかの物より先に置く。
	CreateTuningPanel();

	// 音を立てる自機と敵より先に置いて、毎フレームの最初に古い音を消す。
	noiseBoard_ = scene_->CreateGameObject()->AddComponent<NoiseBoard>();

	CreateLight();
	CreateFloor();
	ReloadStage();
	navGrid_.Reset(stage_, enemySettings.colliderSize.x * 0.5f * gameSettings.characterModelScale);
	CreateStage();

	GameObject* player = CreatePlayer();

	// 敵は狙う相手として自機を受け取るので、自機の後に作る。
	for (int i = 0; i < static_cast<int>(stage_.enemies.size()); i++) {
		CreateEnemy(enemyModels_[i % kEnemyModelCount], stage_.enemies[i], player, static_cast<float>(i) * kEnemyNoiseSeedStep);
	}

	// 爆弾の設置と背後から倒す動作は、自機の操作の後に動かす。
	SettingsSync* objectiveSync = player->AddComponent<SettingsSync>();
	BombObjective* objective = player->AddComponent<BombObjective>(player, player->GetComponent<PlayerController>(), noiseBoard_, stage_.bombPoint, stage_.exitPoint);
	StealthTakedown* takedown = player->AddComponent<StealthTakedown>(player->GetComponent<PlayerController>());
	objectiveSync->apply = [this, objective, takedown]() {
		objective->plantSeconds = gameSettings.objective.plantSeconds;
		objective->interactRadius = gameSettings.objective.interactRadius;
		objective->plantNoiseRadius = gameSettings.objective.plantNoiseRadius;
		objective->fuseSeconds = gameSettings.objective.fuseSeconds;
		objective->exitRadius = gameSettings.objective.exitRadius;
		takedown->range = gameSettings.objective.takedownRange;
		takedown->backHalfAngle = gameSettings.objective.takedownBackHalfAngle;
		takedown->takedownSeconds = gameSettings.objective.takedownSeconds;
	};
	objectiveSync->apply();

	SpriteRenderer* bombBack = CreateHudSprite(assets_->GetWhiteTexture(), 0);
	SpriteRenderer* bombFill = CreateHudSprite(assets_->GetWhiteTexture(), 1);
	scene_->CreateGameObject()->AddComponent<BombHud>(objective, bombBack, bombFill);

	GameObject* gameRule = scene_->CreateGameObject();
	gameRule->AddComponent<GameRule>(player->GetComponent<Health>(), objective);
}

void GameScene::BuildTutorial(Scene* scene) {
	scene_ = scene;
	window_->SetCursorVisible(false);

	// 自機の足音と銃声を受け取る先がいるので、敵がいなくても置く。
	noiseBoard_ = scene_->CreateGameObject()->AddComponent<NoiseBoard>();

	CreateLight();
	CreateFloor();

	std::string error;
	if (!LoadStage(assets_->GetDataDirectory() / kTutorialStagePath, &stage_, &error)) {
		printf("射撃訓練場のステージを読めません: %s\n", error.c_str());
	}
	CreateStage();

	GameObject* player = CreatePlayer();

	std::vector<Target*> targets;
	for (const Vector3& position : stage_.targets) {
		targets.push_back(CreateTarget(position));
	}

	// 案内の文は、照準や弾の表示より手前に、画面の上の真ん中に出す。
	TextRenderer* guide = scene_->CreateGameObject()->AddComponent<TextRenderer>(*font_);
	guide->anchor = {0.5f, 0.0f};
	guide->pivot = {0.5f, 0.0f};
	guide->position = {0.0f, 32.0f};
	guide->fontSize = 40.0f;
	guide->sortingOrder = 3;

	scene_->CreateGameObject()->AddComponent<TutorialRule>(player->GetComponent<PlayerController>(), player->GetComponent<Weapon>(), targets, guide);
}

void GameScene::CreateTuningPanel() {
	GameObject* panel = scene_->CreateGameObject();
	panel->AddComponent<TuningPanel>(&playerSettings, &enemySettings, &gameSettings, &debugSettings, settingsFilePath_, &stageError_);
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

void GameScene::ReloadStage() {
	const int number = std::clamp(debugSettings.stageNumber, 1, kStageCount);
	const std::filesystem::path filePath = assets_->GetDataDirectory() / (kStagePathHead + std::to_string(number) + kStagePathTail);

	std::string error;
	if (LoadStage(filePath, &stage_, &error)) {
		loadedStageNumber_ = number;
		stageError_.clear();
		return;
	}
	stageError_ = "stage" + std::to_string(number) + ".csv " + error;
	printf("ステージを読めません: %s\n", stageError_.c_str());
}

void GameScene::CreateStage() {
	StageRenderer* renderer = scene_->CreateGameObject()->AddComponent<StageRenderer>();
	for (int row = 0; row < stage_.depth; row++) {
		for (int column = 0; column < stage_.width; column++) {
			const Tile tile = stage_.GetTile(column, row);
			const Vector3 center = stage_.GetTileCenter(column, row);
			if (tile == Tile::Wall) {
				AddWallModels(renderer, column, row);
			} else if (tile == Tile::Crate) {
				renderer->Add(crateModel_, MakeAffineMatrix({kCrateScale, kCrateScale, kCrateScale}, {}, center));
				CreateBlocker(center + Vector3{0.0f, kCrateSize * 0.5f, 0.0f}, {kCrateSize, kCrateSize, kCrateSize});
			}
		}
	}
	CreateWallColliders();

	// 的のある練習のステージには、爆弾の設置位置と脱出口がない。
	if (!stage_.targets.empty()) {
		return;
	}
	const Vector3 lift = {0.0f, kMarkHeight, 0.0f};
	renderer->Add(bombMarkModel_, MakeAffineMatrix({1.0f, 1.0f, 1.0f}, {}, stage_.bombPoint + lift));
	renderer->Add(exitMarkModel_, MakeAffineMatrix({1.0f, 1.0f, 1.0f}, {}, stage_.exitPoint + lift));
	renderer->Add(exitFlagModel_, MakeAffineMatrix({1.0f, 1.0f, 1.0f}, {}, stage_.exitPoint));
}

void GameScene::AddWallModels(StageRenderer* renderer, int column, int row) const {
	const bool left = stage_.GetTile(column - 1, row) == Tile::Wall;
	const bool right = stage_.GetTile(column + 1, row) == Tile::Wall;
	const bool back = stage_.GetTile(column, row - 1) == Tile::Wall;
	const bool front = stage_.GetTile(column, row + 1) == Tile::Wall;
	const Vector3 center = stage_.GetTileCenter(column, row);
	const float quarterTurn = std::numbers::pi_v<float> * 0.5f;

	// 壁のモデルはZの向きに1マス分あるので、まっすぐ続くマスはそのまま置く。
	if (left && right && !back && !front) {
		renderer->Add(wallModel_, MakeAffineMatrix({1.0f, 1.0f, 1.0f}, {0.0f, quarterTurn, 0.0f}, center));
		return;
	}
	if (back && front && !left && !right) {
		renderer->Add(wallModel_, MakeAffineMatrix({1.0f, 1.0f, 1.0f}, {}, center));
		return;
	}

	// 角や端や分かれ道は、中心の柱から、つながる向きへ半分の長さの壁を伸ばす。
	renderer->Add(columnModel_, MakeAffineMatrix({1.0f, 1.0f, 1.0f}, {}, center));
	const Vector3 half = {1.0f, 1.0f, 0.5f};
	const float offset = StageData::kTileSize * 0.25f;
	if (left) {
		renderer->Add(wallModel_, MakeAffineMatrix(half, {0.0f, quarterTurn, 0.0f}, center + Vector3{-offset, 0.0f, 0.0f}));
	}
	if (right) {
		renderer->Add(wallModel_, MakeAffineMatrix(half, {0.0f, quarterTurn, 0.0f}, center + Vector3{offset, 0.0f, 0.0f}));
	}
	if (back) {
		renderer->Add(wallModel_, MakeAffineMatrix(half, {}, center + Vector3{0.0f, 0.0f, offset}));
	}
	if (front) {
		renderer->Add(wallModel_, MakeAffineMatrix(half, {}, center + Vector3{0.0f, 0.0f, -offset}));
	}
}

void GameScene::CreateWallColliders() {
	const auto isWall = [this](int column, int row) { return stage_.GetTile(column, row) == Tile::Wall; };
	const float height = kWallHeight;

	// 横に2マス以上続く壁。
	for (int row = 0; row < stage_.depth; row++) {
		for (int column = 0; column < stage_.width; column++) {
			if (!isWall(column, row) || isWall(column - 1, row) || !isWall(column + 1, row)) {
				continue;
			}
			int last = column;
			while (isWall(last + 1, row)) {
				last++;
			}
			const Vector3 center = (stage_.GetTileCenter(column, row) + stage_.GetTileCenter(last, row)) * 0.5f;
			const float length = static_cast<float>(last - column) * StageData::kTileSize + kWallThickness;
			CreateBlocker(center + Vector3{0.0f, height * 0.5f, 0.0f}, {length, height, kWallThickness});
		}
	}

	// 縦に2マス以上続く壁と、どこにもつながらない1マスの壁。
	for (int column = 0; column < stage_.width; column++) {
		for (int row = 0; row < stage_.depth; row++) {
			if (!isWall(column, row) || isWall(column, row - 1)) {
				continue;
			}
			const bool isAlone = !isWall(column, row + 1) && !isWall(column - 1, row) && !isWall(column + 1, row);
			if (!isWall(column, row + 1) && !isAlone) {
				continue;
			}
			int last = row;
			while (isWall(column, last + 1)) {
				last++;
			}
			const Vector3 center = (stage_.GetTileCenter(column, row) + stage_.GetTileCenter(column, last)) * 0.5f;
			const float length = static_cast<float>(last - row) * StageData::kTileSize + kWallThickness;
			CreateBlocker(center + Vector3{0.0f, height * 0.5f, 0.0f}, {kWallThickness, height, length});
		}
	}
}

void GameScene::CreateBlocker(const Vector3& center, const Vector3& size) {
	GameObject* blocker = scene_->CreateGameObject();
	blocker->SetLayer(GameLayer::kWall);
	blocker->GetTransform().translation_ = center;
	blocker->GetTransform().scale_ = size;

	// 動かない物なのでRigidbodyは付けず、当たった相手だけが押し出される。
	blocker->AddComponent<BoxColliderComponent>();
}

Animator* GameScene::AddAnimatedModel(GameObject* gameObject, const ModelHandles& model) {
	SkinnedMeshRenderer* renderer = gameObject->AddComponent<SkinnedMeshRenderer>(model.mesh, model.texture);
	return gameObject->AddComponent<Animator>(model.skeleton, renderer);
}

GameObject* GameScene::CreatePlayer() {
	GameObject* player = scene_->CreateGameObject();
	player->SetLayer(GameLayer::kPlayer);
	player->GetTransform().translation_ = stage_.playerStart;
	const float scale = gameSettings.characterModelScale;
	player->GetTransform().scale_ = {scale, scale, scale};
	SettingsSync* sync = player->AddComponent<SettingsSync>();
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
	weapon->magazineSize = playerSettings.magazineSize;
	weapon->fireSound = fireSound_;
	weapon->reloadStartSound = reloadStartSound_;
	weapon->reloadMidSound = reloadMidSound_;
	weapon->reloadEndSound = reloadEndSound_;
	weapon->bulletLayer = GameLayer::kPlayerBullet;
	weapon->targetLayerMask = GameLayer::ToMask(GameLayer::kEnemy) | GameLayer::ToMask(GameLayer::kWall) | GameLayer::ToMask(GameLayer::kTarget);
	weapon->noiseBoard = noiseBoard_;

	AimSpread* spread = player->AddComponent<AimSpread>();
	Recoil* recoil = player->AddComponent<Recoil>();

	HeldModelRenderer* held = player->AddComponent<HeldModelRenderer>(animator);
	weapon->gun = held;

	// Updateは作った順なので、カメラの物は自機の後に作って追わせる。自機はカメラの行列でマウスの点を求めるので、カメラの部品を先に付ける。
	GameObject* camera = scene_->CreateGameObject();
	camera->GetTransform().rotation_ = {std::numbers::pi_v<float> * 0.5f, 0.0f, 0.0f};
	Camera* cameraComponent = camera->AddComponent<Camera>();

	PlayerController* controller = player->AddComponent<PlayerController>(cameraComponent, weapon, spread, recoil);
	controller->noiseBoard = noiseBoard_;

	// 動いた後の位置と状態でアニメーションを選ぶように、PlayerControllerの後に付ける。
	player->AddComponent<CharacterAnimation>(animator, controller, recoil);

	// 向きが決まった後で視界を出すように、PlayerControllerの後に付ける。
	PlayerVision* vision = player->AddComponent<PlayerVision>(GameLayer::ToMask(GameLayer::kWall));

	// 自機の位置が決まった後で聞くように、PlayerControllerの後に付ける。
	player->AddComponent<Listening>(controller);

	SettingsSync* cameraSync = camera->AddComponent<SettingsSync>();
	AimCamera* aimCamera = camera->AddComponent<AimCamera>(controller, recoil);
	cameraSync->apply = [this, aimCamera]() {
		aimCamera->offset = {0.0f, gameSettings.cameraHeight, 0.0f};
		aimCamera->hipLookAhead = gameSettings.hipLookAhead;
		aimCamera->aimLookAhead = gameSettings.aimLookAhead;
	};
	cameraSync->apply();

	// 作り直さずに効く値は、ここで毎フレーム写す。
	sync->apply = [this, health, weapon, spread, recoil, held, controller, vision]() {
		health->isInvincible = debugSettings.isPlayerInvincible;

		weapon->interval = playerSettings.fireInterval;
		weapon->bulletSpeed = playerSettings.bulletSpeed;
		weapon->bulletDamage = playerSettings.bulletDamage;
		weapon->reloadSeconds = playerSettings.reloadSeconds;
		weapon->noiseRadius = playerSettings.noise.gunshotRadius;

		held->SetModel(playerGunModel_, playerSettings.gun);

		controller->moveSpeed = playerSettings.moveSpeed;
		controller->aimingSpeedScale = playerSettings.aimingSpeedScale;
		controller->sprintSpeedScale = playerSettings.sprintSpeedScale;
		controller->ignoresMouseButtons = debugSettings.isPanelUsingMouse;
		controller->walkNoiseRadius = playerSettings.noise.walkRadius;
		controller->sprintNoiseRadius = playerSettings.noise.sprintRadius;
		controller->aimingNoiseRadius = playerSettings.noise.aimingRadius;
		controller->footstepInterval = playerSettings.noise.footstepInterval;

		spread->hipRadius = playerSettings.spread.hipRadius;
		spread->aimingRadius = playerSettings.spread.aimingRadius;
		spread->bloomPerShot = playerSettings.spread.bloomPerShot;
		spread->maxBloom = playerSettings.spread.maxBloom;
		spread->bloomRecoverPerSecond = playerSettings.spread.bloomRecoverPerSecond;

		// 撃ち続けている扱いが次の弾まで続くように、弾の間隔より長くする。
		recoil->firingSeconds = playerSettings.fireInterval + kFiringMarginSeconds;
		recoil->kickForwardDistance = playerSettings.recoil.kickForwardDistance;
		recoil->kickForwardJitter = playerSettings.recoil.kickForwardJitter;
		recoil->kickSideJitter = playerSettings.recoil.kickSideJitter;
		recoil->aimingKickScale = playerSettings.recoil.aimingKickScale;
		recoil->recoverDistancePerSecond = playerSettings.recoil.recoverDistancePerSecond;
		recoil->cameraKickDistance = playerSettings.recoil.cameraKickDistance;

		vision->halfAngle = playerSettings.vision.halfAngle;
		vision->range = playerSettings.vision.range;
		vision->nearRadius = playerSettings.vision.nearRadius;
		vision->wallRevealDepth = playerSettings.vision.wallRevealDepth;
		vision->showsOutline = debugSettings.showsVisionOutline;
	};
	sync->apply();

	CreateCrosshairHud(controller, weapon, recoil, cameraComponent);
	CreateAmmoHud(weapon);
	CreateHealthHud(health);
	return player;
}

void GameScene::CreateEnemy(const ModelHandles& model, const StageEnemy& stageEnemy, GameObject* target, float noiseSeed) {
	GameObject* enemy = scene_->CreateGameObject();
	enemy->SetLayer(GameLayer::kEnemy);
	enemy->GetTransform().translation_ = stageEnemy.patrolPoints.front();

	// 次の点があればそちらを向いて始め、なければ手前を向いて見張る。
	const Vector3 ahead = stageEnemy.patrolPoints.size() > 1 ? stageEnemy.patrolPoints[1] - stageEnemy.patrolPoints[0] : Vector3{0.0f, 0.0f, -1.0f};
	enemy->GetTransform().rotation_.y = std::atan2(ahead.x, ahead.z);
	const float scale = gameSettings.characterModelScale;
	enemy->GetTransform().scale_ = {scale, scale, scale};
	SettingsSync* sync = enemy->AddComponent<SettingsSync>();
	Animator* animator = AddAnimatedModel(enemy, model);

	BoxColliderComponent* collider = enemy->AddComponent<BoxColliderComponent>();
	collider->SetCenter(enemySettings.colliderCenter);
	collider->SetSize(enemySettings.colliderSize);
	collider->SetCollisionMask(GameLayer::ToMask(GameLayer::kPlayerBullet) | GameLayer::ToMask(GameLayer::kEnemy) | GameLayer::ToMask(GameLayer::kWall));

	// 敵どうしが重ならないように押し出させ、床に当たり判定がないので重力は切る。
	RigidbodyComponent* rigidbody = enemy->AddComponent<RigidbodyComponent>();
	rigidbody->SetGravityScale(0.0f);

	Weapon* weapon = enemy->AddComponent<Weapon>(assets_->GetCubeMesh(), assets_->GetWhiteTexture());
	weapon->fireSound = fireSound_;
	weapon->bulletLayer = GameLayer::kEnemyBullet;
	weapon->targetLayerMask = GameLayer::ToMask(GameLayer::kPlayer) | GameLayer::ToMask(GameLayer::kWall);
	weapon->noiseBoard = noiseBoard_;

	Enemy* behavior = enemy->AddComponent<Enemy>(weapon, target, &navGrid_, noiseBoard_, stageEnemy.patrolPoints, noiseSeed);
	behavior->sightLayerMask = GameLayer::ToMask(GameLayer::kWall);
	EnemyMarker* marker = enemy->AddComponent<EnemyMarker>(behavior, target->GetComponent<PlayerVision>(), target->GetComponent<Listening>(), markerMesh_, markerTexture_);
	enemy->AddComponent<CharacterAnimation>(animator, nullptr, nullptr);
	enemy->AddComponent<Health>(enemySettings.hp);
	enemy->AddComponent<HiddenOutsideVision>(target->GetComponent<PlayerVision>(), collider, enemy->GetComponent<SkinnedMeshRenderer>());

	// 銃も、体と一緒に視界の外では描かない。
	HeldModelRenderer* held = enemy->AddComponent<HeldModelRenderer>(animator);
	weapon->gun = held;
	enemy->AddComponent<HiddenOutsideVision>(target->GetComponent<PlayerVision>(), collider, held);

	// 作り直さずに効く値は、ここで毎フレーム写す。
	sync->apply = [this, weapon, behavior, held, marker]() {
		weapon->interval = enemySettings.fireInterval;
		weapon->bulletSpeed = enemySettings.bulletSpeed;
		weapon->bulletDamage = enemySettings.bulletDamage;
		weapon->bulletTint = enemySettings.bulletTint;
		weapon->noiseRadius = enemySettings.gunshotNoiseRadius;

		held->SetModel(enemyGunModel_, enemySettings.gun);

		behavior->chaseSpeed = enemySettings.chaseSpeed;
		behavior->keepDistance = enemySettings.keepDistance;
		behavior->resumeMargin = enemySettings.resumeMargin;
		behavior->wanderSpeed = enemySettings.wanderSpeed;
		behavior->wanderFrequency = enemySettings.wanderFrequency;
		behavior->repathSeconds = enemySettings.repathSeconds;
		behavior->corpseSeconds = enemySettings.corpseSeconds;
		behavior->patrolSpeed = enemySettings.patrolSpeed;
		behavior->patrolWaitSeconds = enemySettings.patrolWaitSeconds;
		behavior->detectDistance = enemySettings.detectDistance;
		behavior->detectHalfAngle = enemySettings.detectHalfAngle;
		behavior->aiUpdateRadius = enemySettings.aiUpdateRadius;
		behavior->isFrozen = debugSettings.areEnemiesFrozen;
		behavior->showsPath = debugSettings.showsEnemyPaths;
		behavior->showsVision = debugSettings.showsEnemyVision;
		behavior->alertSeconds = enemySettings.alertSeconds;
		behavior->alertSpeed = enemySettings.alertSpeed;
		behavior->loseSightSeconds = enemySettings.loseSightSeconds;
		behavior->lookAroundSpeed = enemySettings.lookAroundSpeed;

		marker->height = enemySettings.markerHeight;
		marker->size = enemySettings.markerSize;
		marker->patrolColor = enemySettings.patrolMarkerColor;
		marker->alertColor = enemySettings.alertMarkerColor;
		marker->attackColor = enemySettings.attackMarkerColor;
	};
	sync->apply();
}

Target* GameScene::CreateTarget(const Vector3& position) {
	GameObject* target = scene_->CreateGameObject();
	target->SetLayer(GameLayer::kTarget);
	target->GetTransform().translation_ = position;
	target->GetTransform().scale_ = {kTargetScale, kTargetScale, kTargetScale};
	target->AddComponent<MeshRenderer>(targetModel_.mesh, targetModel_.texture);

	// 的は面を上に向けて寝かせるので、モデルのZの向きが上になる。弾の高さに届くように、Zの向きに長くする。
	BoxColliderComponent* collider = target->AddComponent<BoxColliderComponent>();
	collider->SetSize({0.6f, 0.6f, 3.0f});
	collider->SetCollisionMask(GameLayer::ToMask(GameLayer::kPlayerBullet));

	target->AddComponent<Health>(1);
	return target->AddComponent<Target>();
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
