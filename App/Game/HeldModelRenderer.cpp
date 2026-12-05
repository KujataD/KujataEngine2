#include "HeldModelRenderer.h"

#include "Core/Math/Matrix4x4.h"
#include "Interface/IRenderQueue.h"
#include "SceneGraph/GameObject.h"

#include <algorithm>
#include <cmath>

using namespace KujataEngine;

HeldModelRenderer::HeldModelRenderer(const Animator* animator) {
	animator_ = animator;
}

void HeldModelRenderer::SetModel(const ModelHandles& model, const GunModel& gun) {
	model_ = model;
	gun_ = gun;
	hasModel_ = true;
}

bool HeldModelRenderer::GetMuzzlePosition(Vector3* position) const {
	// 同じフレームで向きや位置を変えた後に呼ばれるので、行列を作り直してから使う。
	GetOwner()->UpdateWorldTransformSelfAndAncestors();

	Matrix4x4 world;
	if (!MakeGunWorldMatrix(&world)) {
		return false;
	}
	*position = Transform(gun_.muzzlePoint, world);
	return true;
}

bool HeldModelRenderer::GetYawToAim(const Vector3& target, float* yaw) const {
	Matrix4x4 local;
	if (!MakeGunLocalMatrix(&local)) {
		return false;
	}

	const WorldTransform& transform = GetOwner()->GetTransform();
	const Vector3 toTarget = target - transform.translation_;
	const float distance = std::sqrt(toTarget.x * toTarget.x + toTarget.z * toTarget.z);
	if (distance <= 0.0f) {
		return false;
	}

	// 持ち主が向きを変える前の座標で、銃口の位置と銃身の向きを求める。銃のモデルの銃口はZの負の向き。
	const Vector3 muzzle = Transform(gun_.muzzlePoint, local);
	const Vector3 ahead = Transform(gun_.muzzlePoint + Vector3{0.0f, 0.0f, -1.0f}, local) - muzzle;
	const float barrelYaw = std::atan2(ahead.x, ahead.z);

	// 銃身の線は体の中心から横にずれているので、そのずれが点の方向に作る角度の分だけ、体の向きを戻す。
	const float sideOffset = muzzle.x * transform.scale_.x * std::cos(barrelYaw) - muzzle.z * transform.scale_.z * std::sin(barrelYaw);
	const float sideAngle = std::asin(std::clamp(sideOffset / std::max(distance, kMinYawAimDistance), -1.0f, 1.0f));
	*yaw = std::atan2(toTarget.x, toTarget.z) - barrelYaw - sideAngle;
	return true;
}

void HeldModelRenderer::SubmitRender(IRenderQueue* renderQueue) {
	// アニメーションが始まる前は手の位置が分からないので、描かない。
	Matrix4x4 world;
	if (!MakeGunWorldMatrix(&world)) {
		return;
	}
	renderQueue->Submit(model_.mesh, model_.texture, world, {1.0f, 1.0f, 1.0f, 1.0f}, false);
}

bool HeldModelRenderer::MakeGunLocalMatrix(Matrix4x4* local) const {
	Matrix4x4 arm;
	if (!hasModel_ || !animator_->GetBoneSkinMatrix(kHandBone, &arm)) {
		return false;
	}

	// 握る位置を原点にしてから大きさと向きを合わせ、読み込んだときの姿勢の手の位置へ置く。
	const Matrix4x4 inHand = MakeTranslateMatrix(gun_.gripPoint * -1.0f) * MakeScaleMatrix({gun_.scale, gun_.scale, gun_.scale}) * MakeRotateYMatrix(modelYaw + holdYaw) * MakeTranslateMatrix(handPosition);

	// 行ベクトルに掛けるので、手の中の置き方、腕の動きの順に掛ける。
	*local = inHand * arm;
	return true;
}

bool HeldModelRenderer::MakeGunWorldMatrix(Matrix4x4* world) const {
	Matrix4x4 local;
	if (!MakeGunLocalMatrix(&local)) {
		return false;
	}
	*world = local * GetOwner()->GetTransform().matWorld_;
	return true;
}
