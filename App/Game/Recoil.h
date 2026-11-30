#pragma once

#include "Core/Math/Vector3.h"
#include "Interface/ITime.h"
#include "SceneGraph/Component.h"

#include <random>

/// <summary>
/// 撃つたびに銃口を横へ跳ねさせる反動で、撃ち続けると狙いからずれていき、やめると戻る。撃った向きの逆へ体とカメラを押す量も持つ。
/// </summary>
class Recoil : public KujataEngine::Component {
public:
	Recoil(KujataEngine::ITime* time);

	void Update() override;

	/// <summary>
	/// 1発撃った分だけ跳ねさせる。directionは撃った向きで、構えている間は跳ねを小さくする。
	/// </summary>
	void AddShot(const KujataEngine::Vector3& direction, bool isAiming);

	/// <summary>
	/// 狙いの向きを、今の跳ねの角度だけ回した向きにする。
	/// </summary>
	KujataEngine::Vector3 Apply(const KujataEngine::Vector3& direction) const;

	/// <summary>
	/// 今の跳ねの角度をラジアンで返し、Y軸の回転の角度として使う。
	/// </summary>
	float GetKickAngle() const;

	/// <summary>
	/// カメラを撃った向きの逆へ押す今の量を返す。
	/// </summary>
	KujataEngine::Vector3 GetCameraKick() const { return cameraKick_; }

	/// <summary>
	/// 体を撃った向きの逆へ押す今の速度を返し、単位は1秒に進む距離。
	/// </summary>
	KujataEngine::Vector3 GetBodyKickVelocity() const { return bodyKickVelocity_; }

	// 1発ごとに跳ねる角度で、単位は度。
	float kickDegrees = 1.6f;

	// 1発ごとの跳ねに足す、ばらつきの幅で、単位は度。
	float kickJitterDegrees = 1.0f;

	// 1発ごとに跳ねる向きが左右で入れ替わる確率。
	float sideFlipChance = 0.15f;

	// 構えている間に、1発ごとの跳ねへ掛ける割合。
	float aimingKickScale = 0.5f;

	// 跳ねの角度の上限で、単位は度。
	float maxKickDegrees = 14.0f;

	// 最後に撃ってから、撃ち続けている扱いをやめるまでの秒数で、連射の間隔より長くする。
	float firingSeconds = 0.2f;

	// 跳ねが1秒に戻る角度で、単位は度。
	float recoverDegreesPerSecond = 40.0f;

	// 撃ち続けている間に、戻る速さへ掛ける割合で、連射しても戻りすぎないようにする。
	float firingRecoverScale = 0.15f;

	// 1発ごとに体を押す速さで、単位は1秒に進む距離。
	float bodyKickSpeed = 0.8f;

	// 体を押す速さが落ちる速さで、大きいほど早く止まる。単位は1/秒。
	float bodyKickRecoverSharpness = 10.0f;

	// 1発ごとにカメラを押す距離。
	float cameraKickDistance = 0.25f;

	// カメラを押した分が戻る速さで、大きいほど早く戻る。単位は1/秒。
	float cameraKickRecoverSharpness = 14.0f;

private:
	KujataEngine::ITime* time_;

	// 今の跳ねの角度で、単位は度。
	float kickDegrees_ = 0.0f;

	// 次に跳ねる向きで、1か-1。
	float side_ = 1.0f;

	// 最後に撃ってからの秒数。
	float secondsSinceShot_ = 0.0f;

	KujataEngine::Vector3 cameraKick_ = {};
	KujataEngine::Vector3 bodyKickVelocity_ = {};

	std::mt19937 random_;
};
