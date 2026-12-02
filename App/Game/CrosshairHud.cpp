#include "CrosshairHud.h"

#include "Core/Math/Matrix4x4.h"
#include "SceneGraph/GameObject.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace KujataEngine;

CrosshairHud::CrosshairHud(PlayerController* player, Weapon* weapon, Recoil* recoil, const Camera* camera, const std::array<SpriteRenderer*, kTickCount>& ticks, SpriteRenderer* centerDot, SpriteRenderer* ammoBack, SpriteRenderer* ammoFill) {
	player_ = player;
	weapon_ = weapon;
	recoil_ = recoil;
	camera_ = camera;
	ticks_ = ticks;
	lastHitCount_ = weapon->GetHitCount();
	centerDot_ = centerDot;
	ammoBack_ = ammoBack;
	ammoFill_ = ammoFill;
}

void CrosshairHud::Start() {
	window_ = GetService<IWindow>();
	time_ = GetService<ITime>();
}

void CrosshairHud::Update() {
	secondsSinceHit_ += time_->GetDeltaTime();
	if (weapon_->GetHitCount() != lastHitCount_) {
		lastHitCount_ = weapon_->GetHitCount();
		secondsSinceHit_ = 0.0f;
	}

	// 倒れた自機は止まっているので照準も出さず、画面に写せない点のときも隠す。
	const Vector3 aimPoint = recoil_->Apply(player_->GetAimPoint());
	Vector2 center;
	Vector2 ringEdge;
	if (!player_->GetOwner()->IsActive() || !ProjectToScreen(aimPoint, &center) || !ProjectToScreen(aimPoint + Vector3{player_->GetSpreadRadius(), 0.0f, 0.0f}, &ringEdge)) {
		SetVisible(false);
		return;
	}
	SetVisible(true);

	const bool isAiming = player_->IsAiming();
	Vector4 color = isAiming ? aimingColor : normalColor;
	if (weapon_->IsReloading() || player_->IsSprinting()) {
		color = blockedColor;
	}

	// 散らばりの円の縁を画面に写した長さを半径にして、線の内側の端を弾が届く縁にそろえる。
	const float ringRadius = std::max(Vector2::Distance(center, ringEdge), minRingRadius);
	PlaceTicks(center, ringRadius, color);

	Vector4 dotColor = color;
	dotColor.w = isAiming ? color.w : 0.0f;
	PlaceSprite(centerDot_, center, {0.5f, 0.5f}, {centerDotSize, centerDotSize}, dotColor);

	// バーは線の外の右に縦に置き、下の端から上へ伸ばす。画面はYが下向き。
	const Vector2 barBottom = {center.x + ringRadius + tickLength + ammoBarGap, center.y + ammoBarLength * 0.5f};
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

void CrosshairHud::SetVisible(bool isVisible) {
	for (SpriteRenderer* tick : ticks_) {
		tick->GetOwner()->SetActive(isVisible);
	}
	centerDot_->GetOwner()->SetActive(isVisible);
	ammoBack_->GetOwner()->SetActive(isVisible);
	ammoFill_->GetOwner()->SetActive(isVisible);
}

void CrosshairHud::PlaceTicks(const Vector2& center, float ringRadius, const Vector4& color) {
	// 斜めは当たった合図なので、当たった瞬間に濃く出して、hitMarkerSecondsで消す。
	const float hitAlpha = std::clamp(1.0f - secondsSinceHit_ / hitMarkerSeconds, 0.0f, 1.0f);
	Vector4 hitColor = color;
	hitColor.w *= hitAlpha;

	for (int i = 0; i < kTickCount; i++) {
		// 上を0として時計回りに回し、線の長い向きが円の中心を向くようにする。
		const float angle = 2.0f * std::numbers::pi_v<float> * static_cast<float>(i) / static_cast<float>(kTickCount);
		const Vector2 direction = {std::sin(angle), -std::cos(angle)};
		const bool isHitTick = i % 2 != 0;
		const float length = isHitTick ? hitTickLength : tickLength;
		const float distance = ringRadius + length * 0.5f;
		const Vector2 position = {center.x + direction.x * distance, center.y + direction.y * distance};

		SpriteRenderer* tick = ticks_[i];
		tick->rotation = angle;
		PlaceSprite(tick, position, {0.5f, 0.5f}, {tickWidth, length}, isHitTick ? hitColor : color);
	}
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
