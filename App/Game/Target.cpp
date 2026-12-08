#include "Target.h"

#include "Health.h"

#include <algorithm>

using namespace KujataEngine;

void Target::Start() {
	time_ = GetService<ITime>();
	health_ = GetOwner()->GetComponent<Health>();
	GetOwner()->GetTransform().rotation_.x = kStandingAngle;
}

void Target::Update() {
	const float deltaTime = time_->GetDeltaTime();

	// HPが0になったフレームで倒れ始め、時間がたったらHPを戻す。
	if (IsDown()) {
		if (downRemainingSeconds_ <= 0.0f) {
			downRemainingSeconds_ = downSeconds;
		}
		downRemainingSeconds_ -= deltaTime;
		if (downRemainingSeconds_ <= 0.0f) {
			downRemainingSeconds_ = 0.0f;
			health_->Revive();
		}
	}

	// 瞬間で切り替えると当たったのが分かりにくいので、角度は少しずつ回す。
	float& angle = GetOwner()->GetTransform().rotation_.x;
	const float goal = IsDown() ? kDownAngle : kStandingAngle;
	const float step = kTurnSpeed * deltaTime;
	angle = std::clamp(goal, angle - step, angle + step);
}

bool Target::IsDown() const {
	return health_ != nullptr && !health_->IsAlive();
}
