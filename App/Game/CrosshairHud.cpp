#include "CrosshairHud.h"

#include "Core/Math/Matrix4x4.h"
#include "SceneGraph/GameObject.h"

#include <algorithm>

using namespace KujataEngine;

CrosshairHud::CrosshairHud(PlayerController* player, Weapon* weapon, Recoil* recoil, const Camera* camera, IWindow* window, SpriteRenderer* centerDot, SpriteRenderer* aimingRing, SpriteRenderer* hipRing, SpriteRenderer* ammoBack, SpriteRenderer* ammoFill) {
	player_ = player;
	weapon_ = weapon;
	recoil_ = recoil;
	camera_ = camera;
	window_ = window;
	centerDot_ = centerDot;
	aimingRing_ = aimingRing;
	hipRing_ = hipRing;
	ammoBack_ = ammoBack;
	ammoFill_ = ammoFill;
}

void CrosshairHud::Update() {
	// 倒れた自機は止まっているので照準も出さず、画面に写せない点のときも隠す。
	Vector2 center;
	if (!player_->GetOwner()->IsActive() || !ProjectToScreen(recoil_->Apply(player_->GetAimPoint()), &center)) {
		SetVisible(false, false);
		return;
	}

	const bool isAiming = player_->IsAiming();
	SetVisible(true, isAiming);

	Vector4 color = isAiming ? aimingColor : normalColor;
	if (weapon_->IsReloading() || player_->IsSprinting()) {
		color = blockedColor;
	}

	// 撃った直後だけ広げ、pulseSecondsをかけて元の大きさへ戻す。
	const float pulse = std::max(0.0f, 1.0f - recoil_->GetSecondsSinceShot() / pulseSeconds);
	const float ringRadius = (isAiming ? aimingRingRadius : hipRingRadius) * (1.0f + pulseScale * pulse);
	SpriteRenderer* ring = isAiming ? aimingRing_ : hipRing_;
	const float ringSize = ringRadius * 2.0f / (isAiming ? kAimingRingImageRatio : kHipRingImageRatio);
	const Vector2 middle = {0.5f, 0.5f};
	PlaceSprite(ring, center, middle, {ringSize, ringSize}, color);
	PlaceSprite(centerDot_, center, middle, {centerDotSize, centerDotSize}, color);

	// バーは輪の右に縦に置き、下の端から上へ伸ばす。画面はYが下向き。
	const Vector2 barBottom = {center.x + ringRadius + ammoBarGap, center.y + ammoBarLength * 0.5f};
	const Vector2 bottomMiddle = {0.5f, 1.0f};
	PlaceSprite(ammoBack_, barBottom, bottomMiddle, {ammoBarWidth, ammoBarLength}, ammoEmptyColor);

	float ratio = weapon_->magazineSize > 0 ? static_cast<float>(weapon_->GetAmmo()) / static_cast<float>(weapon_->magazineSize) : 1.0f;
	Vector4 fillColor = normalColor;
	if (weapon_->IsReloading()) {
		ratio = weapon_->GetReloadProgress();
		fillColor = blockedColor;
	}
	PlaceSprite(ammoFill_, barBottom, bottomMiddle, {ammoBarWidth, ammoBarLength * ratio}, fillColor);
}

void CrosshairHud::SetVisible(bool isVisible, bool isAiming) {
	centerDot_->GetOwner()->SetActive(isVisible);
	aimingRing_->GetOwner()->SetActive(isVisible && isAiming);
	hipRing_->GetOwner()->SetActive(isVisible && !isAiming);
	ammoBack_->GetOwner()->SetActive(isVisible);
	ammoFill_->GetOwner()->SetActive(isVisible);
}

bool CrosshairHud::ProjectToScreen(const Vector3& worldPoint, Vector2* screenPoint) const {
	const float width = static_cast<float>(window_->GetClientWidth());
	const float height = static_cast<float>(window_->GetClientHeight());
	if (width <= 0.0f || height <= 0.0f) {
		return false;
	}

	// 自機がマウスの点を求めたのと同じ、前のフレームのカメラの行列で写すと、照準がマウスの真下に来る。
	const Matrix4x4 view = Inverse(camera_->GetOwner()->GetTransform().matWorld_);

	// 最初のフレームはカメラの行列がまだ置かれておらず、点がカメラの手前に来て写せないことがある。
	const Vector3 viewPoint = Transform(worldPoint, view);
	if (viewPoint.z < camera_->nearZ) {
		return false;
	}

	const Matrix4x4 projection = MakePerspectiveFovMatrix(camera_->fovYRadians, width / height, camera_->nearZ, camera_->farZ);
	const Matrix4x4 viewport = MakeViewportMatrix(0.0f, 0.0f, width, height, 0.0f, 1.0f);
	const Vector3 pixel = Transform(viewPoint, projection * viewport);
	*screenPoint = {pixel.x, pixel.y};
	return true;
}

void CrosshairHud::PlaceSprite(SpriteRenderer* sprite, const Vector2& screenPoint, const Vector2& pivot, const Vector2& size, const Vector4& color) {
	sprite->pivot = pivot;
	sprite->position = screenPoint;
	sprite->size = size;
	sprite->color = color;
}
