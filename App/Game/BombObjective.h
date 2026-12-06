#pragma once

#include "Core/Math/Vector3.h"
#include "Interface/IInputActions.h"
#include "Interface/ITime.h"
#include "NoiseBoard.h"
#include "PlayerController.h"
#include "SceneGraph/Component.h"

/// <summary>
/// 爆弾の設置点でボタンを長押しして爆弾を置き、起爆までに脱出点へ戻るとクリアになる目標。
/// 設置している間は自機が動けず、小さな音を立てる。起爆までに戻れなければ失敗になる。
/// </summary>
class BombObjective : public KujataEngine::Component {
public:
	enum class Phase {
		// まだ置いていない。
		Ready,

		// 置いている途中。
		Planting,

		// 置いた後で、起爆を待っている。
		Planted,

		// 脱出できた。
		Escaped,

		// 脱出する前に起爆した。
		Exploded,
	};

	BombObjective(const KujataEngine::GameObject* player, PlayerController* controller, NoiseBoard* noiseBoard, const KujataEngine::Vector3& bombPoint, const KujataEngine::Vector3& exitPoint);

	/// <summary>
	/// 爆弾を置くのに使うアクションを登録する。
	/// </summary>
	static void RegisterActions(KujataEngine::IInputActions* inputActions);

	void Start() override;
	void Update() override;

	Phase GetPhase() const { return phase_; }

	/// <summary>
	/// 置いている途中の進みを0から1で返す。
	/// </summary>
	float GetPlantRatio() const;

	/// <summary>
	/// 起爆までの残りを1から0で返す。置く前は1。
	/// </summary>
	float GetFuseRatio() const;

	// 置き終えるまでの長押しの秒数と、設置点にこれより近いと置ける距離。
	float plantSeconds = 3.0f;
	float interactRadius = 1.0f;

	// 置いてから起爆するまでの秒数と、脱出点にこれより近づくと脱出できる距離。
	float fuseSeconds = 45.0f;
	float exitRadius = 1.0f;

	// 置いている間に立てる音が聞こえる距離。
	float plantNoiseRadius = 2.0f;

private:
	static constexpr const char* kInteractAction = "Interact";

	/// <summary>
	/// 自機から点までの水平な距離を返す。
	/// </summary>
	float DistanceTo(const KujataEngine::Vector3& point) const;

	KujataEngine::IInputActions* inputActions_ = nullptr;
	KujataEngine::ITime* time_ = nullptr;
	const KujataEngine::GameObject* player_;
	PlayerController* controller_;
	NoiseBoard* noiseBoard_;
	KujataEngine::Vector3 bombPoint_;
	KujataEngine::Vector3 exitPoint_;

	Phase phase_ = Phase::Ready;
	float plantElapsedSeconds_ = 0.0f;
	float fuseRemainingSeconds_ = 0.0f;
};
