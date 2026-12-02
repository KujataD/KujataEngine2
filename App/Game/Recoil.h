#pragma once

#include "Core/Math/Vector3.h"
#include "Interface/ITime.h"
#include "SceneGraph/Component.h"

#include <random>

/// <summary>
/// 撃つたびに照準の点を撃った向きの奥へ跳ね、毎回ばらばらに少し横へも揺らす反動で、撃ち続けると奥へずれていき、やめると戻る。
/// </summary>
class Recoil : public KujataEngine::Component {
public:
	Recoil();

	void Start() override;
	void Update() override;

	/// <summary>
	/// 1発撃った分だけ跳ねさせる。directionは撃った向きで、構えている間は跳ねを小さくする。
	/// </summary>
	void AddShot(const KujataEngine::Vector3& direction, bool isAiming);

	/// <summary>
	/// 狙っている床の点を、今の跳ねの分だけずらした点にする。
	/// </summary>
	KujataEngine::Vector3 Apply(const KujataEngine::Vector3& aimPoint) const;

	/// <summary>
	/// カメラを撃った向きの逆へ押す今の量を返す。
	/// </summary>
	KujataEngine::Vector3 GetCameraKick() const { return cameraKick_; }

	/// <summary>
	/// 最後に撃ってからの秒数を返す。
	/// </summary>
	float GetSecondsSinceShot() const { return secondsSinceShot_; }

	/// <summary>
	/// 最後に撃ってからfiringSecondsたっていなければ、撃ち続けているとしてtrueを返す。
	/// </summary>
	bool IsFiring() const { return secondsSinceShot_ < firingSeconds; }

	/// <summary>
	/// 今の跳ねで照準の点がずれている量を返す。
	/// </summary>
	KujataEngine::Vector3 GetKickOffset() const { return kickOffset_; }

	/// <summary>
	/// 跳ねの量から指定の分を引く。照準の点がその分だけ動いたときに、見た目の照準を動かさないために使う。
	/// </summary>
	void ShiftKick(const KujataEngine::Vector3& shift) { kickOffset_ = kickOffset_ - shift; }

	// 1発ごとに照準を撃った向きの奥へ跳ねる距離
	float kickForwardDistance = 0.5f;
	// それに足すばらつきの幅。
	float kickForwardJitter = 0.08f;

	// 1発ごとに照準を横へ揺らす距離の最大で、左右どちらへどれだけかは毎回ばらばらに決める。
	float kickSideJitter = 0.5f;

	// 構えている間に、1発ごとの跳ねへ掛ける割合。
	float aimingKickScale = 0.5f;

	// 跳ねでずれる距離の上限。
	float maxKickDistance = 30.0f;

	// 最後に撃ってから、撃ち続けている扱いをやめるまでの秒数で、連射の間隔より長くする。
	float firingSeconds = 0.2f;

	// 跳ねが1秒に戻る距離。
	float recoverDistancePerSecond = 5.0f;

	// 撃ち続けている間に、戻る速さへ掛ける割合で、連射しても戻りすぎないようにする。
	float firingRecoverScale = 0.15f;

	// 1発ごとにカメラを押す距離。
	float cameraKickDistance = 0.12f;

	// カメラを押した分が戻る速さで、大きいほど早く戻る。単位は1/秒。
	float cameraKickRecoverSharpness = 14.0f;

private:
	KujataEngine::ITime* time_ = nullptr;

	// 今の跳ねで照準の点がずれている量で、床の上のXとZ。
	KujataEngine::Vector3 kickOffset_ = {};

	// 最後に撃ってからの秒数で、まだ撃っていなければ大きな値にしておく。
	float secondsSinceShot_ = 1000.0f;

	KujataEngine::Vector3 cameraKick_ = {};

	std::mt19937 random_;
};
