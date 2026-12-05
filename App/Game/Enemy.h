#pragma once

#include "Core/Math/Vector3.h"
#include "Health.h"
#include "Interface/ILineRenderer.h"
#include "Interface/IPhysicsQuery.h"
#include "Interface/ITime.h"
#include "NavGrid.h"
#include "SceneGraph/Component.h"
#include "SceneGraph/GameObject.h"
#include "Weapon.h"

#include <cstddef>
#include <cstdint>
#include <vector>

/// <summary>
/// 狙う相手へ揺れながら近づいて撃ち続け、HPがなくなると倒れて、少し後に消える敵。相手が壁に隠れると、撃たずに壁を回り込んで追う。
/// </summary>
class Enemy : public KujataEngine::Component {
public:
	/// <summary>
	/// noiseSeedを1より大きく離すと、敵ごとに別の揺れ方になる。navGridは回り込む道順を調べるマス目。
	/// </summary>
	Enemy(Weapon* weapon, KujataEngine::GameObject* target, const NavGrid* navGrid, float noiseSeed);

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

	// 回り込んでいる間に、道順を調べ直す間隔の秒数。
	float repathSeconds = 0.5f;

	// 相手が見えるかを調べるときに、遮る物のLayerのマスクと、目の高さ。
	uint32_t sightLayerMask = 0;
	float eyeHeight = 0.5f;

	// HPがなくなってから消えるまでの秒数で、倒れるアニメーションを見せる。
	float corpseSeconds = 1.5f;

	// trueの間は動かず撃たない。道順の線を出すかどうか。どちらも作っている間の確かめに使う。
	bool isFrozen = false;
	bool showsPath = false;

private:
	// 道順の点にこれより近づいたら、次の点へ向かう。
	static constexpr float kArriveDistance = 0.1f;

	// 相手がこれより近いと向きが決まらない。
	static constexpr float kMinAimDistance = 0.01f;

	// モデルの前の向きのずれで、単位はラジアン。
	static constexpr float kModelYawOffset = 0.0f;

	// xとzを別の揺れにするために、ノイズの行を離す幅。
	static constexpr float kAxisRowOffset = 100.0f;

	/// <summary>
	/// 今の道順の残りを線で出す。
	/// </summary>
	void SubmitPathLines() const;

	/// <summary>
	/// 当たらず押されないようにして、corpseSecondsが過ぎたら消す。
	/// </summary>
	void UpdateDead();

	/// <summary>
	/// 相手へ向かう速度とノイズの速度を足して、1回だけ動かす。
	/// </summary>
	void Move(const KujataEngine::Vector3& aimDirection, float targetDistance);

	/// <summary>
	/// 相手との間に遮る物がなければtrueを返す。
	/// </summary>
	bool HasSight() const;

	/// <summary>
	/// A*の道順に沿って相手へ1回だけ動かし、進んだ向きを返す。動かなければ長さ0を返す。
	/// </summary>
	KujataEngine::Vector3 MoveAlongPath();

	/// <summary>
	/// 見た目を指定の水平な向きへ向ける。
	/// </summary>
	void FaceTowards(const KujataEngine::Vector3& direction);

	KujataEngine::ITime* time_ = nullptr;
	KujataEngine::IPhysicsQuery* physicsQuery_ = nullptr;
	KujataEngine::ILineRenderer* lineRenderer_ = nullptr;
	const NavGrid* navGrid_;

	// 今の道順と、次に向かう点の番号と、道順を調べ直すまでの秒数。
	std::vector<KujataEngine::Vector3> path_;
	size_t nextPathIndex_ = 0;
	float repathRemainingSeconds_ = 0.0f;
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
