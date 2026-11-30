#include "CrosshairHud.h"

#include "Core/Math/Matrix4x4.h"
#include "SceneGraph/GameObject.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace KujataEngine;

CrosshairHud::CrosshairHud(PlayerController* player, Weapon* weapon, Recoil* recoil, const WorldTransform* camera, SpriteRenderer* centerDot, SpriteRenderer* aimingRing, SpriteRenderer* hipRing, SpriteRenderer* ammoBack, SpriteRenderer* ammoFill) {
	player_ = player;
	weapon_ = weapon;
	recoil_ = recoil;
	camera_ = camera;
	centerDot_ = centerDot;
	aimingRing_ = aimingRing;
	hipRing_ = hipRing;
	ammoBack_ = ammoBack;
	ammoFill_ = ammoFill;
}

void CrosshairHud::Update() {
	// 倒れた自機は止まっているので、照準も出さない。
	if (!player_->GetOwner()->IsActive()) {
		SetVisible(false, false);
		return;
	}

	const Vector3 origin = player_->GetOwner()->GetTransform().translation_;
	Vector3 toAim = player_->GetAimPoint() - origin;
	toAim.y = 0.0f;
	const float aimDistance = Length(toAim);
	if (aimDistance <= 0.0f) {
		SetVisible(false, false);
		return;
	}
	const bool isAiming = player_->IsAiming();
	SetVisible(true, isAiming);

	// 弾が飛ぶのは反動でずれた向きなので、照準もその向きの先に置く。
	const Vector3 aimDirection = recoil_->Apply(toAim * (1.0f / aimDistance));
	const Vector3 center = origin + aimDirection * aimDistance;

	Vector4 color = isAiming ? aimingColor : normalColor;
	if (weapon_->IsReloading() || player_->IsSprinting()) {
		color = blockedColor;
	}

	// 輪の半径は、弾がその距離で散らばる幅に合わせる。
	const float ringRadius = std::max(minRingRadius, aimDistance * std::tan(player_->GetSpreadHalfAngle()));
	SpriteRenderer* ring = isAiming ? aimingRing_ : hipRing_;
	const float ringSize = ringRadius * 2.0f / (isAiming ? kAimingRingImageRatio : kHipRingImageRatio);
	PlaceSprite(ring, center, ringSize, ringSize, color);
	PlaceSprite(centerDot_, center, centerDotSize, centerDotSize, color);

	// バーは縦に置き、下から伸ばす。画面の上は奥なのでZの正。
	const Vector3 barBottom = center + Vector3{ringRadius + ammoBarGap, 0.0f, -ammoBarLength * 0.5f};
	const Vector3 up = {0.0f, 0.0f, 1.0f};
	PlaceSprite(ammoBack_, barBottom + up * (ammoBarLength * 0.5f), ammoBarWidth, ammoBarLength, ammoEmptyColor);

	float ratio = weapon_->magazineSize > 0 ? static_cast<float>(weapon_->GetAmmo()) / static_cast<float>(weapon_->magazineSize) : 1.0f;
	Vector4 fillColor = normalColor;
	if (weapon_->IsReloading()) {
		ratio = weapon_->GetReloadProgress();
		fillColor = blockedColor;
	}
	const float fillLength = ammoBarLength * ratio;
	PlaceSprite(ammoFill_, barBottom + up * (fillLength * 0.5f), ammoBarWidth, fillLength, fillColor);
}

void CrosshairHud::SetVisible(bool isVisible, bool isAiming) {
	centerDot_->GetOwner()->SetActive(isVisible);
	aimingRing_->GetOwner()->SetActive(isVisible && isAiming);
	hipRing_->GetOwner()->SetActive(isVisible && !isAiming);
	ammoBack_->GetOwner()->SetActive(isVisible);
	ammoFill_->GetOwner()->SetActive(isVisible);
}

Vector3 CrosshairHud::LiftToHudHeight(const Vector3& groundPoint, float* scale) const {
	// カメラから床の点へ引いた線の上で、hudHeightの高さの点を取る。
	const Vector3 cameraPosition = camera_->translation_;
	const float cameraHeight = cameraPosition.y - groundPoint.y;
	if (cameraHeight <= hudHeight) {
		*scale = 1.0f;
		return groundPoint;
	}
	const float t = (cameraHeight - hudHeight) / cameraHeight;
	*scale = t;
	return cameraPosition + (groundPoint - cameraPosition) * t;
}

void CrosshairHud::PlaceSprite(SpriteRenderer* sprite, const Vector3& groundPoint, float width, float height, const Vector4& color) {
	float scale = 1.0f;
	WorldTransform& transform = sprite->GetOwner()->GetTransform();
	transform.translation_ = LiftToHudHeight(groundPoint, &scale);

	// 四角形はXY平面にあるので、X軸で寝かせて真上のカメラへ向ける。
	transform.rotation_ = {std::numbers::pi_v<float> * 0.5f, 0.0f, 0.0f};
	transform.scale_ = {width * scale, height * scale, 1.0f};
	sprite->color = color;
}
