#pragma once

#include "Core/Math/Vector3.h"
#include "Health.h"
#include "Interface/ITime.h"
#include "PlayerController.h"
#include "Recoil.h"
#include "Renderer/Animator.h"
#include "SceneGraph/Component.h"

/// <summary>
/// キャラクターの動きを見て、止まる・歩く・走る・構える・撃つのアニメーションを選び、HPがなくなったら倒れる。
/// 動いているかは位置の変化から決めるので、自機にも敵にも使える。
/// </summary>
class CharacterAnimation : public KujataEngine::Component {
public:
	/// <summary>
	/// controllerとrecoilは、構えと走りと撃ちを読む自機の部品で、敵にはnullptrを渡す。
	/// </summary>
	CharacterAnimation(KujataEngine::Animator* animator, const PlayerController* controller, const Recoil* recoil);

	void Start() override;
	void Update() override;

	// これより速く動いていれば、歩いているとする速さ。単位は1秒に進む距離。
	float walkSpeedThreshold = 0.2f;

	// アニメーションを切り替えるときに、滑らかにつなぐ秒数。
	float fadeSeconds = 0.15f;

private:
	// モデルが持つアニメーションの名前。
	static constexpr const char* kIdleAnimation = "idle";
	static constexpr const char* kWalkAnimation = "walk";
	static constexpr const char* kSprintAnimation = "sprint";
	static constexpr const char* kAimAnimation = "holding-right";
	static constexpr const char* kShootAnimation = "holding-right-shoot";
	static constexpr const char* kDieAnimation = "die";

	// 銃を持つ腕の骨の名前。
	static constexpr const char* kGunArmBone = "arm-right";

	KujataEngine::ITime* time_ = nullptr;
	KujataEngine::Animator* animator_;
	const PlayerController* controller_;
	const Recoil* recoil_;

	// 同じGameObjectのHealthで、付いていなければnullptr。
	const Health* health_ = nullptr;

	// 前のフレームの位置で、速さを求めるのに使う。
	KujataEngine::Vector3 previousPosition_ = {};
};
