#pragma once

/// <summary>
/// 作っている間だけ使う切り替えで、ファイルには保存しない。
/// </summary>
struct DebugSettings {
	bool isPlayerInvincible = false;
	bool areEnemiesFrozen = false;
	bool showsVisionOutline = false;
	bool showsEnemyPaths = false;
	bool showsEnemyVision = false;

	// 次に作り直すときに読むステージの番号で、1から始まる。
	int stageNumber = 1;

	// 調整パネルがマウスを使っている間はtrueで、パネルが毎フレーム書く。
	bool isPanelUsingMouse = false;
};
