#include "Bullet.h"

#include "Core/Math/Matrix4x4.h"
#include "SceneGraph/GameObject.h"
#include "Health.h"

#include <algorithm>

using namespace KujataEngine;

Bullet::Bullet(const Vector3& velocity) {
	velocity_ = velocity;
}

void Bullet::Start() {
	time_ = GetService<ITime>();
	lineRenderer_ = GetService<ILineRenderer>();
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
	}

	// HPのない壁などに当たっても、通り抜けずに消える。
	GetOwner()->Destroy();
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

		const float fade = 1.0f - startRatio;
		const Vector4 color = {
		    tracerColor.x + (1.0f - tracerColor.x) * tracerWhiteRatio,
		    tracerColor.y + (1.0f - tracerColor.y) * tracerWhiteRatio,
		    tracerColor.z + (1.0f - tracerColor.z) * tracerWhiteRatio,
		    tracerColor.w * fade,
		};

		lineRenderer_->SubmitThickLine(start, end, color, tracerWidth, LineWidthUnit::World, true, LineBlend::Screen);
	}
}
