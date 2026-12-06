#include "PlayerController.h"

#include "Core/Math/Matrix4x4.h"
#include "HeldModelRenderer.h"
#include "Physics/ColliderComponent.h"
#include "Physics/RigidbodyComponent.h"
#include "SceneGraph/GameObject.h"

#include <algorithm>
#include <cmath>

using namespace KujataEngine;

PlayerController::PlayerController(Camera* camera, Weapon* weapon, AimSpread* spread, Recoil* recoil) {
	camera_ = camera;
	weapon_ = weapon;
	spread_ = spread;
	recoil_ = recoil;
}

void PlayerController::RegisterActions(IInputActions* inputActions) {
	inputActions->AddAxis2D(kMoveAction);
	inputActions->BindKeys2D(kMoveAction, Key::W, Key::S, Key::A, Key::D);
	inputActions->BindKeys2D(kMoveAction, Key::Up, Key::Down, Key::Left, Key::Right);
	inputActions->BindPadStick(kMoveAction, PadStick::Left);

	inputActions->AddButton(kFireAction);
	//inputActions->BindKey(kFireAction, Key::Space);
	//inputActions->BindPadButton(kFireAction, PadButton::A);
	inputActions->BindMouseButton(kFireAction, MouseButton::Left);

	inputActions->AddButton(kAimAction);
	inputActions->BindMouseButton(kAimAction, MouseButton::Right);
	//inputActions->BindPadButton(kAimAction, PadButton::LeftTrigger);

	inputActions->AddButton(kReloadAction);
	inputActions->BindKey(kReloadAction, Key::R);
	//inputActions->BindPadButton(kReloadAction, PadButton::X);

	inputActions->AddButton(kSprintAction);
	inputActions->BindKey(kSprintAction, Key::Shift);
	//inputActions->BindPadButton(kSprintAction, PadButton::LeftThumb);
}

void PlayerController::Start() {
	inputActions_ = GetService<IInputActions>();
	time_ = GetService<ITime>();
	window_ = GetService<IWindow>();

	// 付ける順によらず見つかるように、全部付け終わった後で探す。
	health_ = GetOwner()->GetComponent<Health>();
}

void PlayerController::Update() {
	// 消すとカメラや敵が持つ参照が切れ、止めると倒れる姿が見えないので、操作だけをやめる。
	if (health_ != nullptr && !health_->IsAlive()) {
		StopOnDeath();
		return;
	}

	WorldTransform& transform = GetOwner()->GetTransform();

	// 動けない間は、構えも走りもやめて何もしない。
	if (isLocked) {
		isAiming_ = false;
		isSprinting_ = false;
		spread_->SetAiming(false);
		return;
	}

	// 2軸の上を奥にして、床の上を動く。
	const Vector2 move = inputActions_->GetAxis2D(kMoveAction);
	const float moveRatio = Length(Vector3{move.x, 0.0f, move.y});
	isAiming_ = !ignoresMouseButtons && inputActions_->IsHeld(kAimAction);
	spread_->SetAiming(isAiming_);
	isSprinting_ = inputActions_->IsHeld(kSprintAction) && !isAiming_ && moveRatio > 0.0f;

	float speed = moveSpeed;
	if (isAiming_) {
		speed *= aimingSpeedScale;
	} else if (isSprinting_) {
		speed *= sprintSpeedScale;
	}
	const float distance = speed * time_->GetDeltaTime();
	transform.translation_.x += move.x * distance;
	transform.translation_.z += move.y * distance;

	// 動いている間は、一定の間隔で足音を立てる。
	footstepRemainingSeconds_ -= time_->GetDeltaTime();
	if (moveRatio > 0.0f && noiseBoard != nullptr && footstepRemainingSeconds_ <= 0.0f) {
		footstepRemainingSeconds_ = footstepInterval;
		const float radius = isSprinting_ ? sprintNoiseRadius : (isAiming_ ? aimingNoiseRadius : walkNoiseRadius);
		noiseBoard->Emit(transform.translation_, radius, GetOwner());
	}

	if (inputActions_->IsPressed(kReloadAction)) {
		weapon_->StartReload();
	}

	// 弾は銃口の高さを飛ぶので、同じ高さでマウスの指す点を求めると、弾が画面の上でも照準を通る。
	Vector3 muzzle = transform.translation_;
	weapon_->gun->GetMuzzlePosition(&muzzle);

	// 最小化中は狙えないので何もしない。
	const Vector2 mousePosition = inputActions_->GetMousePosition();
	if (!PickHorizontalPlane(mousePosition, muzzle.y, &aimPoint_)) {
		return;
	}

	// 前のフレームで戻したマウスはこのフレームの点に入ったので、同じ分を跳ねから引いて照準を止めておく。
	recoil_->ShiftKick(pendingKickShift_);
	pendingKickShift_ = {};

	const bool isFiring = recoil_->IsFiring();
	if (wasFiring_ && !isFiring) {
		ReturnPulledMouse(mousePosition);
	}
	wasFiring_ = isFiring;

	// 反動でずれた照準の点で、見た目の向きと、散らばりの円の中心に使う。
	const Vector3 kickedAimPoint = recoil_->Apply(aimPoint_);
	Vector3 toAim = kickedAimPoint - transform.translation_;
	toAim.y = 0.0f;
	if (Length(toAim) < kMinAimDistance) {
		return;
	}
	FaceTowards(Normalize(toAim));

	// 撃てる間は、体の中心ではなく銃身の延長が照準を通るように向きを直す。走っている間は腕を振るので直さない。
	float gunYaw = 0.0f;
	if (!isSprinting_ && weapon_->gun->GetYawToAim(kickedAimPoint, &gunYaw)) {
		transform.rotation_.y = gunYaw + kModelYawOffset;
	}

	// 押している間は、Weaponの間隔ごとに、散らばりの円の中の1点を通るように撃ち続ける。
	if (!isSprinting_ && !ignoresMouseButtons && inputActions_->IsHeld(kFireAction)) {
		Vector3 target = spread_->PickPoint(kickedAimPoint, GetSpreadRadius());
		Vector3 toTarget = target - transform.translation_;
		toTarget.y = 0.0f;
		if (Length(toTarget) < kMinAimDistance) {
			toTarget = toAim;
			target = kickedAimPoint;
		}
		const Vector3 fireDirection = Normalize(toTarget);
		if (weapon_->TryFire(target)) {
			if (!recoil_->IsFiring()) {
				burstStartMousePosition_ = mousePosition;
			}
			recoil_->AddShot(fireDirection, isAiming_);
			spread_->AddShot();
			wasFiring_ = true;
		}
	}
}

void PlayerController::StopOnDeath() {
	isAiming_ = false;
	isSprinting_ = false;

	// リロードが進んで音が鳴らないように銃を止め、弾が当たらず押されないようにする。
	weapon_->SetEnabled(false);
	if (ColliderComponent* collider = GetOwner()->GetComponent<ColliderComponent>()) {
		collider->SetEnabled(false);
	}
	if (RigidbodyComponent* rigidbody = GetOwner()->GetComponent<RigidbodyComponent>()) {
		rigidbody->SetEnabled(false);
	}
}

void PlayerController::FaceTowards(const Vector3& direction) {
	// Zの正の向きを0とした角度に、モデルのずれを足す。
	GetOwner()->GetTransform().rotation_.y = std::atan2(direction.x, direction.z) + kModelYawOffset;
}


void PlayerController::ReturnPulledMouse(const Vector2& mousePosition) {
	const Vector3 kick = recoil_->GetKickOffset();
	Matrix4x4 worldToScreen;
	if (Length(kick) < kMinAimDistance || !MakeWorldToScreen(&worldToScreen)) {
		return;
	}

	// 跳ねの向きと長さを画面のピクセルで求め、マウスの動きと比べられるようにする。
	const Vector3 kickStart = Transform(aimPoint_, worldToScreen);
	const Vector3 kickEnd = Transform(aimPoint_ + kick, worldToScreen);
	const Vector2 kickOnScreen = {kickEnd.x - kickStart.x, kickEnd.y - kickStart.y};
	const float kickOnScreenLength = Vector2::Length(kickOnScreen);
	if (kickOnScreenLength < 1.0f) {
		return;
	}

	// 跳ねと逆へ引いた分だけを、跳ねの長さを上限に戻し、横へ追いかけた動きは残す。
	const float pulledLength = Vector2::Dot(burstStartMousePosition_ - mousePosition, kickOnScreen) / kickOnScreenLength;
	const float returnRatio = std::clamp(pulledLength, 0.0f, kickOnScreenLength) / kickOnScreenLength;
	if (returnRatio <= 0.0f) {
		return;
	}

	const float x = mousePosition.x + kickOnScreen.x * returnRatio;
	const float y = mousePosition.y + kickOnScreen.y * returnRatio;
	if (window_->SetCursorPosition(static_cast<int>(std::round(x)), static_cast<int>(std::round(y)))) {
		pendingKickShift_ = kick * returnRatio;
	}
}

bool PlayerController::MakeWorldToScreen(Matrix4x4* worldToScreen) {
	// マウスの位置はウィンドウのピクセルなので、ウィンドウの大きさを使う。
	const float width = static_cast<float>(window_->GetClientWidth());
	const float height = static_cast<float>(window_->GetClientHeight());
	if (width <= 0.0f || height <= 0.0f) {
		return false;
	}

	// 今映っている絵の、前のフレームのカメラの行列。
	const Matrix4x4 view = Inverse(camera_->GetOwner()->GetTransform().matWorld_);
	const Matrix4x4 projection = MakePerspectiveFovMatrix(camera_->fovYRadians, width / height, camera_->nearZ, camera_->farZ);
	const Matrix4x4 viewport = MakeViewportMatrix(0.0f, 0.0f, width, height, 0.0f, 1.0f);
	*worldToScreen = view * projection * viewport;
	return true;
}

bool PlayerController::PickHorizontalPlane(const Vector2& screenPosition, float planeY, Vector3* hitPosition) {
	Matrix4x4 worldToScreen;
	if (!MakeWorldToScreen(&worldToScreen)) {
		return false;
	}

	// 描画と同じ行列の逆で、画面の点を世界へ戻す。
	const Matrix4x4 screenToWorld = Inverse(worldToScreen);

	// 深さ0が写す範囲の手前の面に、1が奥の面に当たる。
	const Vector3 nearPoint = Transform({screenPosition.x, screenPosition.y, 0.0f}, screenToWorld);
	const Vector3 farPoint = Transform({screenPosition.x, screenPosition.y, 1.0f}, screenToWorld);
	const Vector3 ray = farPoint - nearPoint;

	// 線が面と平行だと交わらない。
	if (std::abs(ray.y) < 1e-6f) {
		return false;
	}

	// 負なら面がカメラの後ろにある。
	const float t = (planeY - nearPoint.y) / ray.y;
	if (t < 0.0f) {
		return false;
	}

	*hitPosition = nearPoint + ray * t;
	return true;
}
