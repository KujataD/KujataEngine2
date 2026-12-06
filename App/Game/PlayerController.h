#pragma once

#include "AimSpread.h"
#include "Core/Math/Matrix4x4.h"
#include "Core/Math/Vector2.h"
#include "Core/Math/Vector3.h"
#include "Health.h"
#include "Recoil.h"
#include "SceneGraph/Component.h"
#include "Interface/IInputActions.h"
#include "Interface/ITime.h"
#include "Interface/IWindow.h"
#include "Renderer/Camera.h"
#include "NoiseBoard.h"
#include "Weapon.h"

#include <numbers>

/// <summary>
/// 移動し、マウスの方を向いて撃つ自機。構えると遅くなる代わりに弾が散らばりにくくなり、走ると撃てない。
/// </summary>
class PlayerController : public KujataEngine::Component {
public:
	PlayerController(KujataEngine::Camera* camera, Weapon* weapon, AimSpread* spread, Recoil* recoil);

	/// <summary>
	/// 操作に使うアクションを登録する。
	/// </summary>
	static void RegisterActions(KujataEngine::IInputActions* inputActions);

	void Start() override;
	void Update() override;

	bool IsAiming() const { return isAiming_; }
	bool IsSprinting() const { return isSprinting_; }
	bool IsDead() const { return health_ != nullptr && !health_->IsAlive(); }

	/// <summary>
	/// マウスが指す、銃口と同じ高さの点を返す。
	/// </summary>
	const KujataEngine::Vector3& GetAimPoint() const { return aimPoint_; }

	/// <summary>
	/// 今の散らばりの円の半径を返す。
	/// </summary>
	float GetSpreadRadius() const { return spread_->GetRadius(); }

	// 1秒に進む距離。
	float moveSpeed = 3.0f;

	// 構えている間に速さへ掛ける割合。
	float aimingSpeedScale = 0.5f;

	// 走っている間に速さへ掛ける割合。
	float sprintSpeedScale = 1.7f;

	// 足音を伝える場所と、歩き・走り・構えている間に音が聞こえる距離と、足音を立てる間隔の秒数。noiseBoardがnullptrなら立てない。
	NoiseBoard* noiseBoard = nullptr;
	float walkNoiseRadius = 3.0f;
	float sprintNoiseRadius = 8.0f;
	float aimingNoiseRadius = 1.0f;
	float footstepInterval = 0.4f;

	// trueの間は動かず撃たない。爆弾を置く間や敵を倒す間に、ほかの部品が立てる。
	bool isLocked = false;

	// trueの間はマウスのボタンで撃たず構えず、調整パネルを触っている間に使う。
	bool ignoresMouseButtons = false;

private:
	// 次の足音までの残りの秒数。
	float footstepRemainingSeconds_ = 0.0f;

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
	/// 倒れたときに、銃と当たり判定を止める。
	/// </summary>
	void StopOnDeath();

	/// <summary>
	/// 見た目を指定の向きへ向ける。
	/// </summary>
	void FaceTowards(const KujataEngine::Vector3& direction);

	/// <summary>
	/// 画面の点が指す、高さplaneYの水平面上の点を求める。
	/// </summary>
	bool PickHorizontalPlane(const KujataEngine::Vector2& screenPosition, float planeY, KujataEngine::Vector3* hitPosition);

	/// <summary>
	/// 世界の点を画面のピクセルへ写す行列を、前のフレームのカメラで作る。最小化中はfalseを返す。
	/// </summary>
	bool MakeWorldToScreen(KujataEngine::Matrix4x4* worldToScreen);

	/// <summary>
	/// 撃ち終えたときに、撃ち始めから跳ねと逆へマウスを引いた分を、跳ねの量を上限にマウスへ戻す。
	/// </summary>
	void ReturnPulledMouse(const KujataEngine::Vector2& mousePosition);

	KujataEngine::IInputActions* inputActions_ = nullptr;
	KujataEngine::ITime* time_ = nullptr;
	KujataEngine::IWindow* window_ = nullptr;
	KujataEngine::Camera* camera_;
	Weapon* weapon_;
	AimSpread* spread_;
	Recoil* recoil_;

	// 同じGameObjectのHealthで、付いていなければnullptr。
	Health* health_ = nullptr;

	bool isAiming_ = false;
	bool isSprinting_ = false;
	KujataEngine::Vector3 aimPoint_ = {};

	// 前のフレームで撃ち続けていたかどうか。
	bool wasFiring_ = false;

	// 撃ち始めた時のマウスの位置で、単位はピクセル。
	KujataEngine::Vector2 burstStartMousePosition_ = {};

	// マウスを戻した分を世界の長さにした量で、マウスの位置に入る次のフレームで跳ねから引く。
	KujataEngine::Vector3 pendingKickShift_ = {};
};
