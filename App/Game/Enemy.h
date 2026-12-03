#pragma once

#include "Core/Math/Vector3.h"
#include "Health.h"
#include "Interface/ITime.h"
#include "SceneGraph/Component.h"
#include "SceneGraph/GameObject.h"
#include "Weapon.h"

/// <summary>
/// 狙う相手へ揺れながら近づいて撃ち続け、HPがなくなると倒れて、少し後に消える敵。
/// </summary>
class Enemy : public KujataEngine::Component {
public:
	/// <summary>
	/// noiseSeedを1より大きく離すと、敵ごとに別の揺れ方になる。
	/// </summary>
	Enemy(Weapon* weapon, KujataEngine::GameObject* target, float noiseSeed);

	void Start() override;
	void Update() override;

	// 相手へ向かって1秒に進む距離。
	float chaseSpeed = 1.5f;

	// 相手にこれより近づいたら、向かうのをやめる距離。
	float keepDistance = 3.0f;

	// 止まった後、keepDistanceよりこれだけ離れたら、また向かう距離。
	float resumeMargin = 1.0f;

	// ノイズの揺れで1秒に進む距離の目安。
	float wanderSpeed = 1.0f;

	// 揺れの速さで、大きいほどせわしなく向きを変える。
	float wanderFrequency = 0.5f;

	// HPがなくなってから消えるまでの秒数で、倒れるアニメーションを見せる。
	float corpseSeconds = 1.5f;

private:
	// 相手がこれより近いと向きが決まらない。
	static constexpr float kMinAimDistance = 0.01f;

	// モデルの前の向きのずれで、単位はラジアン。
	static constexpr float kModelYawOffset = 0.0f;

	// xとzを別の揺れにするために、ノイズの行を離す幅。
	static constexpr float kAxisRowOffset = 100.0f;

	/// <summary>
	/// 当たらず押されないようにして、corpseSecondsが過ぎたら消す。
	/// </summary>
	void UpdateDead();

	/// <summary>
	/// 相手へ向かう速度とノイズの速度を足して、1回だけ動かす。
	/// </summary>
	void Move(const KujataEngine::Vector3& aimDirection, float targetDistance);

	KujataEngine::ITime* time_ = nullptr;
	Weapon* weapon_;
	KujataEngine::GameObject* target_;
	float noiseSeed_;

	// 動き始めてからの秒数で、ノイズの時間に使う。
	float elapsedSeconds_ = 0.0f;

	// 倒れてからの秒数。
	float deadSeconds_ = 0.0f;

	// 自分と相手のHealthで、付いていなければnullptr。
	const Health* health_ = nullptr;
	const Health* targetHealth_ = nullptr;

	// 相手へ向かっている間はtrueで、止まる距離とまた向かう距離を分けるために覚える。
	bool isChasing_ = true;
};
