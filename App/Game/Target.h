#pragma once

#include "KujataEngine.h"

class Health;

/// <summary>
/// 撃つ練習の的。同じ物のHealthが0になると倒れ、downSeconds秒たつとHPを戻して起き上がる。
/// 真上から見るので、立っている間は面を上に向け、倒れると横を向いて細く見える。
/// </summary>
class Target : public KujataEngine::Component {
public:
	void Start() override;
	void Update() override;

	/// <summary>
	/// 倒れている間ならtrueを返す。
	/// </summary>
	bool IsDown() const;

	// 倒れてから起き上がるまでの秒数。
	float downSeconds = 2.0f;

private:
	// 立っているときと倒れたときの、X軸まわりの角度で、単位はラジアン。
	static constexpr float kStandingAngle = -1.5707963f;
	static constexpr float kDownAngle = 0.0f;

	// 倒れたり起き上がったりするときに回る速さで、単位はラジアン毎秒。
	static constexpr float kTurnSpeed = 12.0f;

	KujataEngine::ITime* time_ = nullptr;
	Health* health_ = nullptr;

	// 起き上がるまでの残りの秒数。
	float downRemainingSeconds_ = 0.0f;
};
