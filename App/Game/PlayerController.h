#pragma once

#include "AimSpread.h"
#include "Core/Math/Vector2.h"
#include "Core/Math/Vector3.h"
#include "Health.h"
#include "Recoil.h"
#include "SceneGraph/Component.h"
#include "Interface/IInputActions.h"
#include "Interface/ITime.h"
#include "Interface/IWindow.h"
#include "Renderer/Camera.h"
#include "Weapon.h"

#include <numbers>

/// <summary>
/// 移動し、マウスの方を向いて撃つ自機。構えると遅くなる代わりに弾が散らばりにくくなり、走ると撃てない。
/// </summary>
class PlayerController : public KujataEngine::Component {
public:
	PlayerController(KujataEngine::IInputActions* inputActions, KujataEngine::ITime* time, KujataEngine::IWindow* window, KujataEngine::Camera* camera, Weapon* weapon, AimSpread* spread, Recoil* recoil);

	/// <summary>
	/// 操作に使うアクションを登録する。
	/// </summary>
	static void RegisterActions(KujataEngine::IInputActions* inputActions);

	void Start() override;
	void Update() override;

	bool IsAiming() const { return isAiming_; }
	bool IsSprinting() const { return isSprinting_; }

	/// <summary>
	/// マウスが指す、自機と同じ高さの点を返す。
	/// </summary>
	const KujataEngine::Vector3& GetAimPoint() const { return aimPoint_; }

	/// <summary>
	/// 今の散らばりの半分の角度をラジアンで返す。
	/// </summary>
	float GetSpreadHalfAngle() const { return spreadHalfAngle_; }

	// 1秒に進む距離。
	float moveSpeed = 3.0f;

	// 構えている間に速さへ掛ける割合。
	float aimingSpeedScale = 0.5f;

	// 走っている間に速さへ掛ける割合。
	float sprintSpeedScale = 1.7f;

private:
	// アクションの名前。
	static constexpr const char* kMoveAction = "Move";
	static constexpr const char* kFireAction = "Fire";
	static constexpr const char* kAimAction = "Aim";
	static constexpr const char* kReloadAction = "Reload";
	static constexpr const char* kSprintAction = "Sprint";

	// マウスがこれより近いと向きが決まらない。
	static constexpr float kMinAimDistance = 0.01f;

	// モデルの前の向きのずれで、単位はラジアン。
	static constexpr float kModelYawOffset = 0.0f;

	/// <summary>
	/// 見た目を指定の向きへ向ける。
	/// </summary>
	void FaceTowards(const KujataEngine::Vector3& direction);

	/// <summary>
	/// 画面の点が指す、高さplaneYの水平面上の点を求める。
	/// </summary>
	bool PickHorizontalPlane(const KujataEngine::Vector2& screenPosition, float planeY, KujataEngine::Vector3* hitPosition);

	KujataEngine::IInputActions* inputActions_;
	KujataEngine::ITime* time_;
	KujataEngine::IWindow* window_;
	KujataEngine::Camera* camera_;
	Weapon* weapon_;
	AimSpread* spread_;
	Recoil* recoil_;

	// 同じGameObjectのHealthで、付いていなければnullptr。
	Health* health_ = nullptr;

	bool isAiming_ = false;
	bool isSprinting_ = false;
	KujataEngine::Vector3 aimPoint_ = {};
	float spreadHalfAngle_ = 0.0f;
};
