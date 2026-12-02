#pragma once

#include "Core/Math/Vector3.h"
#include "Interface/ITime.h"
#include "SceneGraph/Component.h"

#include <random>

/// <summary>
/// 弾の散らばりで、照準の点を中心にした円の中へばらばらに飛ばす。
/// 円は構えると滑らかに縮み、撃つたびに広がって、撃つのをやめると元へ戻る。
/// </summary>
class AimSpread : public KujataEngine::Component {
public:
	explicit AimSpread(KujataEngine::ITime* time);

	void Update() override;

	/// <summary>
	/// 構えているかを伝え、円の大きさを腰だめと構えのどちらへ寄せるかを決める。
	/// </summary>
	void SetAiming(bool isAiming) { isAiming_ = isAiming; }

	/// <summary>
	/// 1発撃った分だけ円を広げる。
	/// </summary>
	void AddShot();

	/// <summary>
	/// 今の散らばりの円の半径を返す。
	/// </summary>
	float GetRadius() const { return baseRadius_ + bloomRadius_; }

	/// <summary>
	/// centerを中心にした半径radiusの床の上の円から、ばらばらに1点選ぶ。
	/// </summary>
	KujataEngine::Vector3 PickPoint(const KujataEngine::Vector3& center, float radius);

	// 腰だめと、構えているときの、撃っていないときの円の半径。
	float hipRadius = 0.6f;
	float aimingRadius = 0.25f;

	// 構えたり戻したりしたときに、円の大きさが寄っていく速さで、大きいほど早い。単位は1/秒。
	float aimSharpness = 10.0f;

	// 1発ごとに広がる半径と、広がりの上限。
	float bloomPerShot = 0.12f;
	float maxBloom = 1.6f;

	// 最後に撃ってから、広がりが戻り始めるまでの秒数。
	float bloomRecoverDelay = 0.1f;

	// 広がりが1秒に戻る半径。
	float bloomRecoverPerSecond = 2.5f;

private:
	KujataEngine::ITime* time_;
	std::mt19937 random_;

	bool isAiming_ = false;

	// 撃っていないときの半径で、腰だめと構えの値の間を滑らかに動く。
	float baseRadius_ = 0.0f;
	bool hasBaseRadius_ = false;

	// 撃って広がった分の半径。
	float bloomRadius_ = 0.0f;

	// 最後に撃ってからの秒数。
	float secondsSinceShot_ = 0.0f;
};
