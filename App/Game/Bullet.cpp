#include "Bullet.h"

#include "Core/Math/Matrix4x4.h"
#include "SceneGraph/GameObject.h"
#include "Health.h"

#include <algorithm>

using namespace KujataEngine;

Bullet::Bullet(ITime* time, ILineRenderer* lineRenderer, const Vector3& velocity) {
	time_ = time;
	lineRenderer_ = lineRenderer;
	velocity_ = velocity;
}

void Bullet::OnTriggerEnter(KujataEngine::GameObject* other) {
	// 同じフレームで当たり済みの物は数えない。
	if (GetOwner()->IsDestroyed() || other->IsDestroyed()) {
		return;
	}

	if (Health* othersHealth = other->GetComponent<Health>()) {
		othersHealth->Damage(damage);
		if (hitCounter != nullptr) {
			(*hitCounter)++;
		}
		GetOwner()->Destroy();
	}
}

void Bullet::Update() {
	const float deltaTime = time_->GetDeltaTime();
	GetOwner()->GetTransform().translation_ += velocity_ * deltaTime;

	aliveSeconds_ += deltaTime;
	if (aliveSeconds_ >= lifeSeconds) {
		GetOwner()->Destroy();
		return;
	}

	SubmitTracer();
}

void Bullet::SubmitTracer() {
	const float speed = Length(velocity_);
	if (speed <= 0.0f) {
		return;
	}

	// 撃った直後は、筋が銃口より後ろへはみ出さないように、飛んだ距離までにする。
	const float length = speed * std::min(tracerSeconds, aliveSeconds_);
	const Vector3 head = GetOwner()->GetTransform().translation_;
	const Vector3 backward = velocity_ * (-length / speed);

	// 線は1本の中で色を変えられないので、短く分けて尾の側ほど薄くする。
	for (int i = 0; i < kTracerSegmentCount; i++) {
		const float startRatio = static_cast<float>(i) / static_cast<float>(kTracerSegmentCount);
		const float endRatio = static_cast<float>(i + 1) / static_cast<float>(kTracerSegmentCount);
		const Vector3 start = head + backward * startRatio;
		const Vector3 end = head + backward * endRatio;

		Vector4 coreColor = tracerColor;
		coreColor.w *= 1.0f - startRatio;
		Vector4 glowColor = coreColor;
		glowColor.w *= tracerGlowRatio;

		lineRenderer_->SubmitThickLine(start, end, glowColor, tracerGlowWidth, LineWidthUnit::World, true, LineBlend::Screen);
		lineRenderer_->SubmitThickLine(start, end, coreColor, tracerCoreWidth, LineWidthUnit::World, true, LineBlend::Screen);
	}
}
