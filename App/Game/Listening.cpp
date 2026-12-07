#include "Listening.h"

using namespace KujataEngine;

Listening::Listening(PlayerController* controller) {
	controller_ = controller;
}

void Listening::RegisterActions(IInputActions* inputActions) {
	inputActions->AddButton(kListenAction);
	inputActions->BindKey(kListenAction, Key::Q);
}

void Listening::Start() {
	inputActions_ = GetService<IInputActions>();
}

void Listening::Update() {
	isListening_ = !controller_->IsDead() && inputActions_->IsHeld(kListenAction);
}

bool Listening::IsHeard(const Vector3& position) const {
	if (!isListening_) {
		return false;
	}
	Vector3 toTarget = position - GetOwner()->GetTransform().translation_;
	toTarget.y = 0.0f;
	return Length(toTarget) <= hearingRadius;
}