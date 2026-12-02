#include "GameRule.h"

#include "GameLayers.h"
#include "SceneNames.h"
#include "SceneGraph/GameObject.h"
#include "SceneGraph/Scene.h"

#include <cstdio>

using namespace KujataEngine;

GameRule::GameRule(Health* playerHealth) {
	playerHealth_ = playerHealth;
}

void GameRule::Start() {
	inputActions_ = GetService<IInputActions>();
	sceneSwitcher_ = GetService<ISceneSwitcher>();
}

void GameRule::RegisterActions(IInputActions* inputActions) {
	inputActions->AddButton(kRetryAction);
	inputActions->BindKey(kRetryAction, Key::I);

	inputActions->AddButton(kBackToTitleAction);
	inputActions->BindKey(kBackToTitleAction, Key::Enter);
	inputActions->BindPadButton(kBackToTitleAction, PadButton::Start);
}

void GameRule::Update() {
	// デバッグ用のキーなので、決着の前でも受け付ける。
	if (inputActions_->IsPressed(kRetryAction)) {
		sceneSwitcher_->ChangeScene(SceneName::kGame);
		return;
	}

	if (isFinished_) {
		if (inputActions_->IsPressed(kBackToTitleAction)) {
			sceneSwitcher_->ChangeScene(SceneName::kTitle);
		}
		return;
	}

	// 相打ちは負けにするので、自機を先に見る。
	if (!playerHealth_->IsAlive()) {
		printf("敗北\n");
	} else if (!HasEnemy()) {
		printf("勝利\n");
	} else {
		return;
	}
	isFinished_ = true;
	printf("Enterでタイトルへ\n");
}

bool GameRule::HasEnemy() const {
	// Sceneに名前やタグの検索がないので、Layerで敵を見分ける。
	for (const std::unique_ptr<GameObject>& gameObject : GetScene()->GetGameObjects()) {
		if (gameObject->GetLayer() == GameLayer::kEnemy && !gameObject->IsDestroyed()) {
			return true;
		}
	}
	return false;
}
