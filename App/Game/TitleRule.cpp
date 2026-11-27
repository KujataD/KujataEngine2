#include "TitleRule.h"

#include "SceneNames.h"

#include <cstdio>

using namespace KujataEngine;

void TitleRule::RegisterActions(IInputActions* inputActions) {
	inputActions->AddButton(kStartAction);
	inputActions->BindKey(kStartAction, Key::Enter);
	inputActions->BindKey(kStartAction, Key::Space);
	inputActions->BindPadButton(kStartAction, PadButton::A);
	inputActions->BindPadButton(kStartAction, PadButton::Start);
}

void TitleRule::Start() {
	inputActions_ = GetService<IInputActions>();
	sceneSwitcher_ = GetService<ISceneSwitcher>();

	// 文字を描く仕組みがまだないので、案内はコンソールに出す。
	printf("タイトル: EnterかSpaceで開始\n");
}

void TitleRule::Update() {
	if (inputActions_->IsPressed(kStartAction)) {
		sceneSwitcher_->ChangeScene(SceneName::kGame);
	}
}
