#pragma once

#include "Interface/IInputActions.h"
#include "Interface/ISceneSwitcher.h"
#include "SceneGraph/Component.h"

/// <summary>
/// タイトルで開始の入力を待ち、押されたらゲームのシーンへ切り替える。
/// </summary>
class TitleRule : public KujataEngine::Component {
public:
	/// <summary>
	/// 開始に使うアクションを登録する。
	/// </summary>
	static void RegisterActions(KujataEngine::IInputActions* inputActions);

	void Start() override;
	void Update() override;

private:
	// アクションの名前。
	static constexpr const char* kStartAction = "StartGame";

	KujataEngine::IInputActions* inputActions_ = nullptr;
	KujataEngine::ISceneSwitcher* sceneSwitcher_ = nullptr;
};
