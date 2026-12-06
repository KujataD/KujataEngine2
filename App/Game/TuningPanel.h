#pragma once

#include "DebugSettings.h"
#include "EnemySettings.h"
#include "GameSettings.h"
#include "Interface/ISceneSwitcher.h"
#include "PlayerSettings.h"
#include "SceneGraph/Component.h"

#include <filesystem>
#include <string>

/// <summary>
/// 調整項目をimguiのウィンドウで書き換え、保存と読み込みとゲームの作り直しをする。USE_IMGUIがない構成では何も出さない。
/// </summary>
class TuningPanel : public KujataEngine::Component {
public:
	/// <summary>
	/// 渡す設定は、このコンポーネントより長く残るものにする。filePathは保存と読み込みに使うファイル。
	/// stageErrorは、ステージを読めなかった理由で、読めていれば空。
	/// </summary>
	TuningPanel(PlayerSettings* player, EnemySettings* enemy, GameSettings* game, DebugSettings* debug, const std::filesystem::path& filePath, const std::string* stageError);

	void Start() override;
	void Update() override;

private:
	void DrawFileButtons();
	void DrawStageTab();
	void DrawPlayerTab();
	void DrawEnemyTab();
	void DrawGameTab();
	void DrawDebugTab();

	KujataEngine::ISceneSwitcher* sceneSwitcher_ = nullptr;
	PlayerSettings* player_;
	EnemySettings* enemy_;
	GameSettings* game_;
	DebugSettings* debug_;
	std::filesystem::path filePath_;
	const std::string* stageError_;

	// 保存や読み込みの結果を知らせる文。
	std::string status_;
};
