#pragma once

/// <summary>
/// 爆弾の設置と脱出、背後から倒す動作の調整項目。
/// </summary>
struct ObjectiveSettings {
	// 置き終えるまでの長押しの秒数と、設置点に近づく距離と、置く間に立てる音が聞こえる距離。
	float plantSeconds = 3.0f;
	float interactRadius = 1.0f;
	float plantNoiseRadius = 2.0f;

	// 置いてから起爆するまでの秒数と、脱出点に近づく距離。
	float fuseSeconds = 45.0f;
	float exitRadius = 1.0f;

	// 背後から倒せる距離と、敵の真後ろから片側へ開ける角度(ラジアン)と、倒す間に動けない秒数。
	// 両側で240度にして、敵の前の120度だけ外す。
	float takedownRange = 1.5f;
	float takedownBackHalfAngle = 2.0943951f;
	float takedownSeconds = 0.5f;
};

/// <summary>
/// 自機と敵のどちらでもない、ゲーム全体の調整項目。
/// </summary>
struct GameSettings {
	// 自機の真上に置くカメラの高さ。
	float cameraHeight = 15.0f;

	// マウスが画面の縦の端にあるときにカメラをずらす距離で、腰だめと構えている間。
	float hipLookAhead = 1.5f;
	float aimLookAhead = 1.5f;

	// 自機と敵のモデルの大きさの倍率で、背が1くらいになる。
	float characterModelScale = 1.5f;

	// 爆弾と背後から倒す動作。
	ObjectiveSettings objective;
};
