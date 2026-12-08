#include "TutorialRule.h"

#include "PlayerController.h"
#include "SceneNames.h"
#include "Target.h"
#include "Weapon.h"

#include <cmath>

using namespace KujataEngine;

TutorialRule::TutorialRule(PlayerController* controller, Weapon* weapon, const std::vector<Target*>& targets, TextRenderer* text) {
	controller_ = controller;
	weapon_ = weapon;
	targets_ = targets;
	text_ = text;
}

void TutorialRule::RegisterActions(IInputActions* inputActions) {
	inputActions->AddButton(kConfirmAction);
	inputActions->BindKey(kConfirmAction, Key::Enter);
	inputActions->BindKey(kConfirmAction, Key::Space);
	inputActions->BindPadButton(kConfirmAction, PadButton::A);
}

void TutorialRule::Start() {
	time_ = GetService<ITime>();
	inputActions_ = GetService<IInputActions>();
	sceneSwitcher_ = GetService<ISceneSwitcher>();
	wasDown_.assign(targets_.size(), false);
	BeginStep(kMove);
}

void TutorialRule::Update() {
	const float deltaTime = time_->GetDeltaTime();
	CountKnockdowns();

	// リロードは、始めてから詰め終わるまでを見る。
	const bool isReloading = weapon_->IsReloading();
	if (isReloading && !wasReloading_) {
		hasStartedReload_ = true;
	}
	wasReloading_ = isReloading;

	if (controller_->IsSprinting()) {
		sprintSeconds_ += deltaTime;
	}

	if (stepIndex_ == kFinish) {
		if (inputActions_->IsPressed(kConfirmAction)) {
			sceneSwitcher_->ChangeScene(SceneName::kTitle);
		}
		return;
	}

	if (clearedRemainingSeconds_ > 0.0f) {
		clearedRemainingSeconds_ -= deltaTime;
		if (clearedRemainingSeconds_ <= 0.0f) {
			BeginStep(stepIndex_ + 1);
		}
		return;
	}

	if (IsStepCleared()) {
		clearedRemainingSeconds_ = kClearedSeconds;
		text_->text = "できた！";
		return;
	}
	ShowStep();
}

bool TutorialRule::IsStepCleared() const {
	switch (stepIndex_) {
	case kMove: {
		const Vector3 moved = controller_->GetOwner()->GetTransform().translation_ - stepStartPosition_;
		return std::sqrt(moved.x * moved.x + moved.z * moved.z) >= kMoveDistance;
	}
	case kShoot:
		return knockdownCount_ >= kShootCount;
	case kReload:
		return hasStartedReload_ && !weapon_->IsReloading();
	case kAimShoot:
		return knockdownCount_ >= kAimShootCount;
	case kSprint:
		return sprintSeconds_ >= kSprintSeconds;
	default:
		return false;
	}
}

void TutorialRule::ShowStep() {
	// 何番目の手順かを頭に付け、数える手順は進み具合も出す。
	const std::string head = std::to_string(stepIndex_ + 1) + "/" + std::to_string(kFinish) + "  ";
	switch (stepIndex_) {
	case kMove:
		text_->text = head + "WASDで移動する";
		break;
	case kShoot:
		text_->text = head + "左クリックで撃って、的を" + std::to_string(kShootCount) + "つ倒す  " + std::to_string(knockdownCount_) + "/" + std::to_string(kShootCount);
		break;
	case kReload:
		text_->text = head + "Rでリロードする";

		// 弾が減っていないとリロードできないので、先に撃たせる。
		if (!weapon_->IsReloading() && weapon_->GetAmmo() >= weapon_->magazineSize) {
			text_->text += "\n（1発撃ってから）";
		}
		break;
	case kAimShoot:
		text_->text = head + "右クリックで構えて、的を" + std::to_string(kAimShootCount) + "つ倒す";
		break;
	case kSprint:
		text_->text = head + "Shiftを押しながら移動して走る";
		break;
	case kFinish:
		text_->text = "おしまい！\nEnterでタイトルへ戻る";
		break;
	default:
		break;
	}
}

void TutorialRule::BeginStep(int stepIndex) {
	stepIndex_ = stepIndex;
	knockdownCount_ = 0;
	stepStartPosition_ = controller_->GetOwner()->GetTransform().translation_;
	hasStartedReload_ = false;
	sprintSeconds_ = 0.0f;
	clearedRemainingSeconds_ = 0.0f;
	ShowStep();
}

void TutorialRule::CountKnockdowns() {
	for (size_t i = 0; i < targets_.size(); i++) {
		const bool isDown = targets_[i]->IsDown();
		if (isDown && !wasDown_[i]) {
			// 構えて倒す手順では、構えずに倒したのは数えない。
			if (stepIndex_ != kAimShoot || controller_->IsAiming()) {
				knockdownCount_++;
			}
		}
		wasDown_[i] = isDown;
	}
}
