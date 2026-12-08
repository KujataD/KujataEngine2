#include "TitleRule.h"

#include "SceneNames.h"

using namespace KujataEngine;

void TitleRule::RegisterActions(IInputActions* inputActions) {
	inputActions->AddButton(kStartAction);
	inputActions->BindKey(kStartAction, Key::Enter);
	inputActions->BindKey(kStartAction, Key::Space);
	inputActions->BindPadButton(kStartAction, PadButton::A);
	inputActions->BindPadButton(kStartAction, PadButton::Start);

	inputActions->AddButton(kTutorialAction);
	inputActions->BindKey(kTutorialAction, Key::T);
}

void TitleRule::Start() {
	inputActions_ = GetService<IInputActions>();
	sceneSwitcher_ = GetService<ISceneSwitcher>();
}

void TitleRule::Update() {
	if (inputActions_->IsPressed(kStartAction)) {
		sceneSwitcher_->ChangeScene(SceneName::kGame);
	} else if (inputActions_->IsPressed(kTutorialAction)) {
		sceneSwitcher_->ChangeScene(SceneName::kTutorial);
	}
}
