#pragma once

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
};
