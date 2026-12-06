#pragma once

#include "BombObjective.h"
#include "Health.h"
#include "Interface/IInputActions.h"
#include "Interface/ISceneSwitcher.h"
#include "SceneGraph/Component.h"

/// <summary>
/// 爆弾を置いて脱出したら勝ち、自機が倒れるか脱出前に起爆したら負けを1回だけ知らせ、決着の後の入力でタイトルへ戻す。
/// </summary>
class GameRule : public KujataEngine::Component {
public:
	GameRule(Health* playerHealth, const BombObjective* objective);

	/// <summary>
	/// リトライとタイトルへ戻るのに使うアクションを登録する。
	/// </summary>
	static void RegisterActions(KujataEngine::IInputActions* inputActions);

	void Start() override;
	void Update() override;

private:
	// アクションの名前。
	static constexpr const char* kRetryAction = "Retry";
	static constexpr const char* kBackToTitleAction = "BackToTitle";

	KujataEngine::IInputActions* inputActions_ = nullptr;
	KujataEngine::ISceneSwitcher* sceneSwitcher_ = nullptr;
	Health* playerHealth_;
	const BombObjective* objective_;

	// 勝ち負けを知らせた後はtrue。
	bool isFinished_ = false;
};
