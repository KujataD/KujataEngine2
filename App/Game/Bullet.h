#pragma once

#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "Interface/ICollisionListener.h"
#include "Interface/ILineRenderer.h"
#include "Interface/ITime.h"
#include "SceneGraph/Component.h"

#include <memory>

/// <summary>
/// まっすぐ飛び、何かに当たるか、決まった秒数がたつと消える弾。飛んできた後ろへ、光の筋を引く。
/// </summary>
class Bullet : public KujataEngine::Component , public KujataEngine::ICollisionListener {
public:
	Bullet(KujataEngine::ITime* time, KujataEngine::ILineRenderer* lineRenderer, const KujataEngine::Vector3& velocity);

	void OnTriggerEnter(KujataEngine::GameObject* other) override;
	void Update() override;

	// 撃ってから消えるまでの秒数。
	float lifeSeconds = 2.0f;

	// 当たった相手から減らすHP。
	int damage = 4;

	// 光の筋の長さを決める秒数で、この間に進む距離だけ後ろへ伸ばす。
	float tracerSeconds = 0.06f;

	// 光の筋の太さ。Weaponが撃つときに、弾の大きさから決めて上書きする。
	float tracerWidth = 0.16f;

	// 光の筋の色で、尾へ向かって薄くなる。Weaponが撃つときに、bulletTintで上書きする。
	KujataEngine::Vector4 tracerColor = {1.0f, 0.9f, 0.8f, 1.0f};

	// 光の筋の色を白へ寄せる割合で、白く飛んで光って見えるようにする。
	float tracerWhiteRatio = 1.0f;

	// 当たったら1足す数で、撃った側が持つ。撃った側が先に消えても数えられるように、共有で持つ。
	std::shared_ptr<int> hitCounter;

private:
	// 光の筋を尾へ向かって薄くするために分ける数。
	static constexpr int kTracerSegmentCount = 4;

	/// <summary>
	/// 今の位置から後ろへ、光の筋を頼む。
	/// </summary>
	void SubmitTracer();

	KujataEngine::ITime* time_;
	KujataEngine::ILineRenderer* lineRenderer_;
	KujataEngine::Vector3 velocity_;
	float aliveSeconds_ = 0.0f;
};
