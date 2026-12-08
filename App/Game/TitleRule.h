#pragma once

#include "KujataEngine.h"

/// <summary>
/// タイトルで開始の入力を待ち、押されたらゲームのシーンへ、チュートリアルの入力ならチュートリアルのシーンへ切り替える。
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
	static constexpr const char* kTutorialAction = "StartTutorial";

	KujataEngine::IInputActions* inputActions_ = nullptr;
	KujataEngine::ISceneSwitcher* sceneSwitcher_ = nullptr;
};
