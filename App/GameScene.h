#pragma once

#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "Interface/AssetHandle.h"
#include "Interface/IAssetLibrary.h"
#include "Interface/IInputActions.h"
#include "Interface/IWindow.h"
#include "SceneGraph/Scene.h"

class Health;
class PlayerController;
class Recoil;
class Weapon;

namespace KujataEngine {
class Animator;
class Camera;
class SpriteRenderer;
}

/// <summary>
/// 見下ろし型シューティングの物を最初の状態で置く。
/// </summary>
class GameScene {
public:
	/// <summary>
	/// GPUへの転送に間に合うようにアセットとコードで作るメッシュを用意し、使うアクションを登録するので、起動のときに1回だけ呼ぶ。
	/// </summary>
	void Setup(KujataEngine::IAssetLibrary* assets, KujataEngine::IInputActions* inputActions, KujataEngine::IWindow* window);

	/// <summary>
	/// 空のSceneにゲームの物を最初の状態で置く。
	/// </summary>
	void Build(KujataEngine::Scene* scene);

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
	int playerMagazineSize = 8;
	float playerReloadSeconds = 1.6f;

	// 自機と敵のモデルの大きさの倍率で、背が1くらいになる。
	float characterModelScale = 1.5f;

	// 足元から弾を出す高さで、自機と敵の体の真ん中に合わせる。
	float characterMuzzleHeight = 0.5f;

	// 敵が撃つ間隔で、単位は秒。
	float enemyFireInterval = 1.0f;

	// 敵の弾が1秒に進む距離。
	float enemyBulletSpeed = 40.0f;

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

	// 残りの弾の表示に並べる、弾1発の画像。
	static constexpr const char* kAmmoTexturePath = "Textures/handgun_ammo.png";

	// 自機と敵が撃つ音と、自機がリロードを始めたとき、途中、詰め終わったときの音。
	static constexpr const char* kFireSoundPath = "Sounds/Shot.mp3";
	static constexpr const char* kReloadStartSoundPath = "Sounds/se_reload_start.mp3";
	static constexpr const char* kReloadMidSoundPath = "Sounds/se_reload_mid.mp3";
	static constexpr const char* kReloadEndSoundPath = "Sounds/se_reload_end.mp3";

	// 敵の数と、敵ごとに順に使うモデル。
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
	/// 照準を置く。
	/// </summary>
	void CreateCrosshairHud(PlayerController* player, Weapon* weapon, Recoil* recoil, const KujataEngine::Camera* camera);

	/// <summary>
	/// 画面の右下に、弾倉の弾の数だけ弾の画像を並べる。
	/// </summary>
	void CreateAmmoHud(const Weapon* weapon);

	/// <summary>
	/// 画面の左下に、自機のHPのバーを置く。
	/// </summary>
	void CreateHealthHud(const Health* health);

	// Buildの間だけ使う、物を置く先。
	KujataEngine::Scene* scene_ = nullptr;

	KujataEngine::IAssetLibrary* assets_ = nullptr;
	KujataEngine::IWindow* window_ = nullptr;

	// Setupで用意しておくアセット。
	KujataEngine::ModelHandles playerModel_;
	KujataEngine::ModelHandles enemyModels_[kEnemyCount];
	KujataEngine::TextureHandle floorTexture_;
	KujataEngine::TextureHandle ammoTexture_;
	KujataEngine::MeshHandle floorMesh_;
	KujataEngine::SoundHandle fireSound_;
	KujataEngine::SoundHandle reloadStartSound_;
	KujataEngine::SoundHandle reloadMidSound_;
	KujataEngine::SoundHandle reloadEndSound_;
};
