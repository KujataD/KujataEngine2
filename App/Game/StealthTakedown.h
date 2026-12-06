#pragma once

#include "Interface/IInputActions.h"
#include "Interface/ITime.h"
#include "PlayerController.h"
#include "SceneGraph/Component.h"

/// <summary>
/// 気づかれていない敵の背後でボタンを押すと、弾を使わず音も立てずに倒す。倒す間は短く自機が動けない。
/// </summary>
class StealthTakedown : public KujataEngine::Component {
public:
	explicit StealthTakedown(PlayerController* controller);

	/// <summary>
	/// 倒すのに使うアクションを登録する。
	/// </summary>
	static void RegisterActions(KujataEngine::IInputActions* inputActions);

	void Start() override;
	void Update() override;

	// 倒せる敵までの距離と、敵の真後ろから片側へ開ける角度(ラジアン)。倒す間に動けない秒数。
	float range = 1.5f;
	float backHalfAngle = 2.0943951f;
	float takedownSeconds = 0.5f;

private:
	static constexpr const char* kTakedownAction = "Takedown";

	/// <summary>
	/// 条件を満たす敵のうち、いちばん近い敵を倒してtrueを返す。
	/// </summary>
	bool TakeDownNearestEnemy();

	KujataEngine::IInputActions* inputActions_ = nullptr;
	KujataEngine::ITime* time_ = nullptr;
	PlayerController* controller_;

	// 倒す動作の残りの秒数。
	float remainingSeconds_ = 0.0f;
};
