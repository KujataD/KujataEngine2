#pragma once

#include "Core/Math/Vector3.h"
#include "Interface/ITime.h"
#include "SceneGraph/Component.h"

#include <random>

/// <summary>
/// 撃つたびに広がって時間で戻る弾の散らばりで、動くと広く、構えると狭くなる。
/// </summary>
class AimSpread : public KujataEngine::Component {
public:
	AimSpread(KujataEngine::ITime* time);

	void Update() override;

	/// <summary>
	/// 1発撃った分だけ散らばりを広げる。
	/// </summary>
	void AddShot();

	/// <summary>
	/// 今の散らばりの半分の角度をラジアンで返す。moveRatioは0で止まっていて1で全速。
	/// </summary>
	float GetHalfAngle(float moveRatio, bool isAiming) const;

	/// <summary>
	/// 水平な向きを、左右halfAngleの中でばらばらに振った向きにする。
	/// </summary>
	KujataEngine::Vector3 Scatter(const KujataEngine::Vector3& direction, float halfAngle);

	// 止まって構えずに撃つときの散らばりの半分の角度で、単位は度。
	float baseDegrees = 3.0f;

	// 全速で動いているときに足す角度で、単位は度。
	float moveDegrees = 6.0f;

	// 1発ごとに足す角度で、単位は度。
	float shotDegrees = 1.5f;

	// 最後に撃ってから、撃ち続けている扱いをやめるまでの秒数で、連射の間隔より長くする。
	float firingSeconds = 0.3f;

	// 撃って広がった分が1秒に戻る角度で、単位は度。
	float recoverDegreesPerSecond = 10.0f;

	// 撃ち続けている間に、戻る速さへ掛ける割合で、連射しても戻りすぎないようにする。
	float firingRecoverScale = 0.4f;

	// 構えているときに全体へ掛ける割合。
	float aimingScale = 0.35f;

	// 散らばりの半分の角度の上限で、単位は度。
	float maxDegrees = 18.0f;

private:
	KujataEngine::ITime* time_;

	// 撃って広がった分で、単位は度。
	float bloomDegrees_ = 0.0f;

	// 最後に撃ってからの秒数。
	float secondsSinceShot_ = 0.0f;

	std::mt19937 random_;
};
