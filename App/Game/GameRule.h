#pragma once

#include "Health.h"
#include "Interface/IInputActions.h"
#include "Interface/ISceneSwitcher.h"
#include "SceneGraph/Component.h"

/// <summary>
/// 敵が全滅したら勝ち、自機が倒れたら負けを1回だけ知らせ、決着の後の入力でタイトルへ戻す。
/// </summary>
class GameRule : public KujataEngine::Component {
public:
	GameRule(Health* playerHealth);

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

	/// <summary>
	/// 消す印の付いていない敵が1体でもいればtrueを返す。
	/// </summary>
	bool HasEnemy() const;

	KujataEngine::IInputActions* inputActions_ = nullptr;
	KujataEngine::ISceneSwitcher* sceneSwitcher_ = nullptr;
	Health* playerHealth_;

	// 勝ち負けを知らせた後はtrue。
	bool isFinished_ = false;
};
