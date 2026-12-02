#pragma once

#include "Core/Math/Vector3.h"
#include "Interface/IInputActions.h"
#include "Interface/ITime.h"
#include "Interface/IWindow.h"
#include "PlayerController.h"
#include "Recoil.h"
#include "SceneGraph/Component.h"

/// <summary>
/// 真上から自機を追い、マウスの方へ視界を先にずらすカメラで、構えている間は大きくずらし、撃つと反動で押される。
/// </summary>
class AimCamera : public KujataEngine::Component {
public:
	AimCamera(KujataEngine::IInputActions* inputActions, KujataEngine::ITime* time, KujataEngine::IWindow* window, PlayerController* player, Recoil* recoil);

	void Start() override;
	void Update() override;

	// 自機から見たカメラの位置。
	KujataEngine::Vector3 offset = {0.0f, 20.0f, 0.0f};

	// マウスが画面の縦の端にあるときにずらす距離。
	float hipLookAhead = 1.5f;

	// 構えている間に、マウスが画面の縦の端にあるときにずらす距離。
	float aimLookAhead = hipLookAhead;

	// 目標の位置へ寄る速さで、大きいほど早く追いつく。単位は1/秒。
	float followSharpness = 8.0f;

private:
	// 画面の端より外のマウスでずらしすぎないように、中心からの割合をここで止める。
	static constexpr float kMaxScreenRatio = 1.5f;

	/// <summary>
	/// 自機の位置とマウスから、カメラが向かう位置を求める。
	/// </summary>
	KujataEngine::Vector3 ComputeTargetPosition() const;

	KujataEngine::IInputActions* inputActions_;
	KujataEngine::ITime* time_;
	KujataEngine::IWindow* window_;
	PlayerController* player_;
	Recoil* recoil_;

	// 反動を足す前の、自機を追っている位置。
	KujataEngine::Vector3 followPosition_ = {};
};
