#pragma once

#include "KujataEngine.h"
#include "Game/DebugSettings.h"
#include "Game/EnemySettings.h"
#include "Game/GameSettings.h"
#include "Game/NavGrid.h"
#include "Game/NoiseBoard.h"
#include "Game/PlayerSettings.h"
#include "Game/StageData.h"

#include <filesystem>
#include <string>

class Health;
class PlayerController;
class Recoil;
class StageRenderer;
class Target;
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

	/// <summary>
	/// 空のSceneに、的を撃って操作を覚える射撃訓練場を置く。
	/// </summary>
	void BuildTutorial(KujataEngine::Scene* scene);

	// 床の厚みと、床の画像1枚が並ぶ一辺の長さ。
	float floorThickness = 0.2f;
	float floorTileSize = 2.0f;

	// 自機と敵とゲーム全体の調整項目で、調整パネルで書き換える。
	PlayerSettings playerSettings;
	EnemySettings enemySettings;
	GameSettings gameSettings;

	// 作っている間の切り替え。
	DebugSettings debugSettings;

private:
	// 調整項目を保存するファイルで、データのフォルダからの場所。
	static constexpr const char* kSettingsPath = "Settings/tuning.json";

	// 床の画像。
	// 敵の頭の上に出す目の画像。白いので、色を掛けて状態を見せる。
	static constexpr const char* kMarkerTexturePath = "Kenney/cursor-pack/PNG/Basic/Double/look_b.png";
	static constexpr const char* kFloorTexturePath = "Kenney/prototype-textures/PNG/Dark/texture_01.png";

	// 自機のモデル。
	static constexpr const char* kPlayerModelPath = "Kenney/mini-characters/Models/FBX format/character-male-d.fbx";

	// 残りの弾の表示に並べる、弾1発の画像。
	static constexpr const char* kAmmoTexturePath = "Textures/handgun_ammo.png";

	// 自機と敵が撃つ音と、自機がリロードを始めたとき、途中、詰め終わったときの音。
	static constexpr const char* kFireSoundPath = "Sounds/Shot.mp3";
	static constexpr const char* kReloadStartSoundPath = "Sounds/se_reload_start.mp3";
	static constexpr const char* kReloadMidSoundPath = "Sounds/se_reload_mid.mp3";
	static constexpr const char* kReloadEndSoundPath = "Sounds/se_reload_end.mp3";

	// 敵に順に使うモデル。
	static constexpr int kEnemyModelCount = 3;
	static constexpr const char* kEnemyModelPaths[kEnemyModelCount] = {
	    "Kenney/mini-characters/Models/FBX format/character-male-b.fbx",
	    "Kenney/mini-characters/Models/FBX format/character-male-g.fbx",
	    "Kenney/mini-characters/Models/FBX format/character-female-c.fbx",
	};

	// 敵ごとに別の揺れ方にするノイズの種の間隔。
	static constexpr float kEnemyNoiseSeedStep = 10.0f;

	// ステージの数と、マップのCSVのデータのフォルダからの場所。{}の代わりに番号を入れる。
	static constexpr int kStageCount = 3;
	static constexpr const char* kStagePathHead = "Stages/stage";
	static constexpr const char* kStagePathTail = ".csv";

	// 射撃訓練場のマップのCSVの、データのフォルダからの場所。
	static constexpr const char* kTutorialStagePath = "Stages/tutorial.csv";

	// 的のモデルと、モデルに掛ける大きさ。
	static constexpr const char* kTargetModelPath = "Kenney/prototype-kit/Models/FBX format/target-a-round.fbx";
	static constexpr float kTargetScale = 1.5f;

	// 案内の文に使う文字。
	static constexpr const char* kFontPath = "Fonts/YuseiMagic.json";

	// 壁と木箱と目印のモデル。
	static constexpr const char* kWallModelPath = "Kenney/prototype-kit/Models/FBX format/wall.fbx";
	static constexpr const char* kColumnModelPath = "Kenney/prototype-kit/Models/FBX format/column.fbx";
	static constexpr const char* kCrateModelPath = "Kenney/prototype-kit/Models/FBX format/crate.fbx";
	static constexpr const char* kBombMarkModelPath = "Kenney/prototype-kit/Models/FBX format/indicator-special-cross.fbx";
	static constexpr const char* kExitMarkModelPath = "Kenney/prototype-kit/Models/FBX format/indicator-special-area.fbx";
	static constexpr const char* kExitFlagModelPath = "Kenney/prototype-kit/Models/FBX format/flag.fbx";

	// 壁の当たり判定の厚みと高さで、壁のモデルに合わせる。
	static constexpr float kWallThickness = 0.2f;
	static constexpr float kWallHeight = 1.0f;

	// 木箱のモデル(一辺0.5)に掛ける大きさと、掛けた後の一辺の長さ。
	static constexpr float kCrateScale = 1.6f;
	static constexpr float kCrateSize = 0.5f * kCrateScale;

	// 床の目印を、床にめり込まないように浮かせる高さ。
	static constexpr float kMarkHeight = 0.01f;

	// 撃ち続けている扱いをやめるまでの秒数にするときに、自機の弾の間隔へ足す秒数。
	static constexpr float kFiringMarginSeconds = 0.1f;

	/// <summary>
	/// 調整パネルを置く。
	/// </summary>
	void CreateTuningPanel();

	/// <summary>
	/// 斜めから当たる光を置く。
	/// </summary>
	void CreateLight();

	/// <summary>
	/// 床として薄く広い箱を置く。メッシュは床の大きさで作ってあるので、大きさは掛けない。
	/// </summary>
	void CreateFloor();

	/// <summary>
	/// 今の番号のステージのCSVを読み直す。読めなければ前のマップのままにして、理由を覚える。
	/// </summary>
	void ReloadStage();

	/// <summary>
	/// ステージの壁と木箱と目印を置く。
	/// </summary>
	void CreateStage();

	/// <summary>
	/// 隣の壁とつながる向きに合わせて、壁のマス1つ分の見た目を足す。
	/// </summary>
	void AddWallModels(StageRenderer* renderer, int column, int row) const;

	/// <summary>
	/// 横か縦に続く壁を、まとめて1つの当たり判定にする。
	/// </summary>
	void CreateWallColliders();

	/// <summary>
	/// 人と弾を止め、視界を遮る、見えない箱を置く。
	/// </summary>
	void CreateBlocker(const KujataEngine::Vector3& center, const KujataEngine::Vector3& size);

	/// <summary>
	/// 自機を置き、カメラと照準も一緒に置いて、自機を返す。
	/// </summary>
	KujataEngine::GameObject* CreatePlayer();

	/// <summary>
	/// 骨で動かすモデルと、そのアニメーションを再生する部品をgameObjectに付け、再生する部品を返す。
	/// </summary>
	KujataEngine::Animator* AddAnimatedModel(KujataEngine::GameObject* gameObject, const KujataEngine::ModelHandles& model);

	/// <summary>
	/// 自機の弾とほかの敵に当たり、巡回してtargetを見つけると撃つ敵を置く。
	/// </summary>
	void CreateEnemy(const KujataEngine::ModelHandles& model, const StageEnemy& stageEnemy, KujataEngine::GameObject* target, float noiseSeed);

	/// <summary>
	/// 自機の弾が当たると倒れ、しばらくすると起き上がる的を置く。
	/// </summary>
	Target* CreateTarget(const KujataEngine::Vector3& position);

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

	// 調整項目を保存するファイル。
	std::filesystem::path settingsFilePath_;

	// 今出しているステージと、その番号と、読めなかった理由。
	StageData stage_;
	int loadedStageNumber_ = 0;
	std::string stageError_;

	// 敵が道順を調べる、壁を書き込んだマス目。
	NavGrid navGrid_;

	// 銃声や足音を集める部品で、Buildのたびに作り直す。
	NoiseBoard* noiseBoard_ = nullptr;

	// Setupで用意しておくアセット。
	KujataEngine::ModelHandles playerModel_;
	KujataEngine::ModelHandles enemyModels_[kEnemyModelCount];
	KujataEngine::ModelHandles wallModel_;
	KujataEngine::ModelHandles columnModel_;
	KujataEngine::ModelHandles crateModel_;
	KujataEngine::ModelHandles bombMarkModel_;
	KujataEngine::ModelHandles exitMarkModel_;
	KujataEngine::ModelHandles exitFlagModel_;
	KujataEngine::ModelHandles playerGunModel_;
	KujataEngine::ModelHandles enemyGunModel_;
	KujataEngine::ModelHandles targetModel_;
	const KujataEngine::FontData* font_ = nullptr;
	KujataEngine::TextureHandle floorTexture_;
	KujataEngine::TextureHandle ammoTexture_;
	KujataEngine::MeshHandle floorMesh_;
	KujataEngine::MeshHandle markerMesh_;
	KujataEngine::TextureHandle markerTexture_;
	KujataEngine::SoundHandle fireSound_;
	KujataEngine::SoundHandle reloadStartSound_;
	KujataEngine::SoundHandle reloadMidSound_;
	KujataEngine::SoundHandle reloadEndSound_;
};
