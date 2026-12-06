#pragma once

#include "Core/Math/Vector3.h"
#include "Health.h"
#include "Interface/ILineRenderer.h"
#include "Interface/IPhysicsQuery.h"
#include "Interface/ITime.h"
#include "NavGrid.h"
#include "NoiseBoard.h"
#include "SceneGraph/Component.h"
#include "SceneGraph/GameObject.h"
#include "Weapon.h"

#include <cstddef>
#include <cstdint>
#include <vector>

/// <summary>
/// 敵の状態。
/// </summary>
enum class EnemyState {
	// 決まった点を巡回している。
	Patrol,

	// 音が聞こえて、その場所を調べている。
	Alert,

	// 相手を見つけたか撃たれて、近づいて撃ち続けている。
	Attack,
};

/// <summary>
/// 決まった点を巡回し、音が聞こえたら調べに行き、相手を見つけるか撃たれると、揺れながら近づいて撃ち続ける敵。
/// 相手が壁に隠れると、撃たずに壁を回り込んで追う。HPがなくなると倒れて、少し後に消える。
/// </summary>
class Enemy : public KujataEngine::Component {
public:
	/// <summary>
	/// noiseSeedを1より大きく離すと、敵ごとに別の揺れ方になる。navGridは回り込む道順を調べるマス目で、
	/// noiseBoardは音を聞く場所。patrolPointsは順に回る点で、1つだけならその場で見張る。
	/// </summary>
	Enemy(Weapon* weapon, KujataEngine::GameObject* target, const NavGrid* navGrid, const NoiseBoard* noiseBoard, const std::vector<KujataEngine::Vector3>& patrolPoints, float noiseSeed);

	void Start() override;
	void Update() override;

	EnemyState GetState() const { return state_; }

	/// <summary>
	/// 向いている水平な向きを返す。
	/// </summary>
	KujataEngine::Vector3 GetForward() const;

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

	// 巡回で1秒に進む距離と、点に着いてから次へ向かうまでの秒数。
	float patrolSpeed = 1.0f;
	float patrolWaitSeconds = 1.0f;

	// 相手を見つけて攻撃に移る距離と、向いている向きから片側への角度で、角度の単位はラジアン。この扇に壁なしで入ると、すぐ見つける。
	float detectDistance = 6.0f;
	float detectHalfAngle = 0.9f;

	// 相手からこの距離より遠いと、AIを動かさず止まっている。倒れる動きは距離によらず進む。
	float aiUpdateRadius = 25.0f;

	// 音を聞いてから巡回に戻るまでの秒数と、調べに行く速さ。
	float alertSeconds = 8.0f;
	float alertSpeed = 1.5f;

	// 攻撃中に相手が見えなくなってから警戒に下がるまでの秒数と、追った先で見渡す回る速さ(ラジアン/秒)。
	float loseSightSeconds = 8.0f;
	float lookAroundSpeed = 2.0f;

	// HPがなくなってから消えるまでの秒数で、倒れるアニメーションを見せる。
	float corpseSeconds = 1.5f;

	// trueの間は動かず撃たない。道順の線を出すかどうか。どちらも作っている間の確かめに使う。
	bool isFrozen = false;
	bool showsPath = false;

	// 見つける扇を線で出すかどうか。
	bool showsVision = false;

private:
	// 道順の点にこれより近づいたら、次の点へ向かう。
	static constexpr float kArriveDistance = 0.1f;

	// 相手がこれより近いと向きが決まらない。
	static constexpr float kMinAimDistance = 0.01f;

	// モデルの前の向きのずれで、単位はラジアン。
	static constexpr float kModelYawOffset = 0.0f;

	// xとzを別の揺れにするために、ノイズの行を離す幅。
	static constexpr float kAxisRowOffset = 100.0f;

	// 調べに行く場所にこれより近づいたら、着いたことにする。
	static constexpr float kAlertArriveDistance = 0.5f;

	// 相手が見えなくなってから、この秒数の間だけは追う先を相手の今の位置に更新し続ける。
	static constexpr float kGoalFollowSeconds = 1.0f;

	// 見つける扇を描く線の数。
	static constexpr int kVisionSegments = 16;

	/// <summary>
	/// 巡回の点を順に回る処理を、1回だけ進める。
	/// </summary>
	void Patrol();

	/// <summary>
	/// 音の場所へ向かい、着いたら待つ処理を1回だけ進め、時間が過ぎたら巡回に戻す。
	/// </summary>
	void UpdateAlert();

	/// <summary>
	/// 聞こえる音があれば、いちばん近い音の場所をpositionに入れてtrueを返す。
	/// </summary>
	bool HearNoise(KujataEngine::Vector3* position) const;

	/// <summary>
	/// 相手を見つける扇を、壁で切れた形で線に出す。
	/// </summary>
	void SubmitVisionLines() const;

	/// <summary>
	/// 向いている側の近くに、遮る物なく相手がいればtrueを返す。
	/// </summary>
	bool CanDetectTarget() const;

	/// <summary>
	/// まっすぐ行ける先の点まで道順を進めてから、destinationへ向けて指定の速さで1回だけ動かし、進んだ向きを返す。
	/// </summary>
	KujataEngine::Vector3 FollowPath(const KujataEngine::Vector3& destination, float speed);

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
	/// A*の道順に沿ってgoalへ1回だけ動かし、進んだ向きを返す。動かなければ長さ0を返す。
	/// </summary>
	KujataEngine::Vector3 MoveAlongPath(const KujataEngine::Vector3& goal);

	/// <summary>
	/// 見た目を指定の水平な向きへ向ける。
	/// </summary>
	void FaceTowards(const KujataEngine::Vector3& direction);

	KujataEngine::ITime* time_ = nullptr;
	KujataEngine::IPhysicsQuery* physicsQuery_ = nullptr;
	KujataEngine::ILineRenderer* lineRenderer_ = nullptr;
	const NavGrid* navGrid_;
	const NoiseBoard* noiseBoard_;

	// 今の道順と、次に向かう点の番号と、道順を調べ直すまでの秒数。
	std::vector<KujataEngine::Vector3> path_;
	size_t nextPathIndex_ = 0;
	float repathRemainingSeconds_ = 0.0f;

	// 巡回の点と、次に向かう点の番号と、点で待つ残りの秒数。
	std::vector<KujataEngine::Vector3> patrolPoints_;
	size_t patrolIndex_ = 0;
	float waitRemainingSeconds_ = 0.0f;

	// 今の状態と、調べに行く音の場所と、巡回に戻るまでの残りの秒数。
	EnemyState state_ = EnemyState::Patrol;
	KujataEngine::Vector3 alertPoint_ = {};
	float alertRemainingSeconds_ = 0.0f;

	// 攻撃中に追う先と、相手が見えなくなってからの秒数。
	KujataEngine::Vector3 goalPoint_ = {};
	float lostSightSeconds_ = 0.0f;

	// 撃たれたことが分かるように、前のフレームのHPを覚える。
	int lastHp_ = 0;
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
