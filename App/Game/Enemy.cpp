#include "Enemy.h"

#include "Core/Math/Noise.h"
#include "Physics/ColliderComponent.h"
#include "Physics/RigidbodyComponent.h"

#include <algorithm>
#include <cmath>

using namespace KujataEngine;

Enemy::Enemy(Weapon* weapon, GameObject* target, const NavGrid* navGrid, const NoiseBoard* noiseBoard, const std::vector<Vector3>& patrolPoints, float noiseSeed) {
	noiseBoard_ = noiseBoard;
	patrolPoints_ = patrolPoints;
	weapon_ = weapon;
	target_ = target;
	navGrid_ = navGrid;
	noiseSeed_ = noiseSeed;
}

void Enemy::Start() {
	time_ = GetService<ITime>();
	physicsQuery_ = GetService<IPhysicsQuery>();
	lineRenderer_ = GetService<ILineRenderer>();

	// 付ける順によらず見つかるように、全部付け終わった後で探す。
	health_ = GetOwner()->GetComponent<Health>();
	targetHealth_ = target_->GetComponent<Health>();
	lastHp_ = health_ != nullptr ? health_->GetHP() : 0;
}

Vector3 Enemy::GetForward() const {
	const float yaw = GetOwner()->GetTransform().rotation_.y - kModelYawOffset;
	return {std::sin(yaw), 0.0f, std::cos(yaw)};
}

void Enemy::Update() {
	GameObject* owner = GetOwner();
	if (health_ != nullptr && !health_->IsAlive()) {
		UpdateDead();
		return;
	}

	// 倒れた相手は止まっているので、動かず撃たない。
	if (targetHealth_ != nullptr && !targetHealth_->IsAlive()) {
		return;
	}

	// 遠い敵は動かさず、近くの敵だけAIを動かす。
	Vector3 toTargetFar = target_->GetTransform().translation_ - owner->GetTransform().translation_;
	toTargetFar.y = 0.0f;
	if (Length(toTargetFar) > aiUpdateRadius) {
		return;
	}

	if (showsPath) {
		SubmitPathLines();
	}
	if (showsVision) {
		SubmitVisionLines();
	}
	if (isFrozen) {
		return;
	}

	// 撃たれたら、見えていなくても気づく。
	const bool isDamaged = health_ != nullptr && health_->GetHP() < lastHp_;
	lastHp_ = health_ != nullptr ? health_->GetHP() : 0;

	// どの状態でも、撃たれるか扇に入ったら攻撃に移る。
	if (state_ != EnemyState::Attack && (isDamaged || CanDetectTarget())) {
		// 巡回や調べに行く道順は捨てて、すぐ相手への道順を調べる。
		state_ = EnemyState::Attack;
		path_.clear();
		repathRemainingSeconds_ = 0.0f;
		goalPoint_ = target_->GetTransform().translation_;
		lostSightSeconds_ = 0.0f;
	}
	if (state_ == EnemyState::Patrol) {
		if (HearNoise(&alertPoint_)) {
			state_ = EnemyState::Alert;
			alertRemainingSeconds_ = alertSeconds;
			path_.clear();
		} else {
			Patrol();
		}
		return;
	}
	if (state_ == EnemyState::Alert) {
		UpdateAlert();
		return;
	}

	// 相手への水平な向きで、移動と弾の両方に使う。
	Vector3 toTarget = target_->GetTransform().translation_ - owner->GetTransform().translation_;
	toTarget.y = 0.0f;
	const float targetDistance = Length(toTarget);
	if (targetDistance < kMinAimDistance) {
		return;
	}
	const Vector3 aimDirection = Normalize(toTarget);

	// 相手が見えていて、近いか、まっすぐ歩いて行ければ、直接向かう。そうでなければ道順をたどる。
	const bool hasSight = HasSight();

	// 追う先は、見えている間と、見えなくなってから少しの間だけ、相手の今の位置に更新する。
	lostSightSeconds_ = hasSight ? 0.0f : lostSightSeconds_ + time_->GetDeltaTime();
	if (lostSightSeconds_ <= kGoalFollowSeconds) {
		goalPoint_ = target_->GetTransform().translation_;
	}

	// 見失ったまま時間が過ぎたら、最後に追った先を調べる警戒に下がる。
	if (lostSightSeconds_ >= loseSightSeconds) {
		state_ = EnemyState::Alert;
		alertPoint_ = goalPoint_;
		alertRemainingSeconds_ = alertSeconds;
		path_.clear();
		return;
	}

	const bool isDirect = hasSight && (targetDistance <= keepDistance || navGrid_->IsStraightWalkable(owner->GetTransform().translation_, target_->GetTransform().translation_));
	if (isDirect) {
		// 次に隠れたときに、すぐ道順を調べるようにする。
		path_.clear();
		repathRemainingSeconds_ = 0.0f;
		FaceTowards(aimDirection);
		Move(aimDirection, targetDistance);
	} else {
		isChasing_ = true;
		Vector3 toGoal = goalPoint_ - owner->GetTransform().translation_;
		toGoal.y = 0.0f;
		if (!hasSight && Length(toGoal) <= kAlertArriveDistance) {
			// 追う先に着いても見えなければ、その場で見渡す。
			owner->GetTransform().rotation_.y += lookAroundSpeed * time_->GetDeltaTime();
		} else {
			const Vector3 moveDirection = MoveAlongPath(goalPoint_);
			if (hasSight) {
				FaceTowards(aimDirection);
			} else if (Length(moveDirection) > 0.0f) {
				FaceTowards(moveDirection);
			}
		}
	}

	// 見えている間は、Weaponの間隔ごとに撃ち続ける。
	if (hasSight) {
		weapon_->TryFire(target_->GetTransform().translation_);
	}
}

void Enemy::Patrol() {
	if (patrolPoints_.empty()) {
		return;
	}
	if (waitRemainingSeconds_ > 0.0f) {
		waitRemainingSeconds_ -= time_->GetDeltaTime();
		return;
	}

	const Vector3 position = GetOwner()->GetTransform().translation_;
	const Vector3 destination = patrolPoints_[patrolIndex_];
	Vector3 toDestination = destination - position;
	toDestination.y = 0.0f;
	if (Length(toDestination) <= kArriveDistance) {
		patrolIndex_ = (patrolIndex_ + 1) % patrolPoints_.size();
		waitRemainingSeconds_ = patrolWaitSeconds;
		path_.clear();
		return;
	}

	if (path_.empty()) {
		path_ = navGrid_->FindPath(position, destination);
		nextPathIndex_ = 0;

		// たどり着けない点は飛ばす。
		if (path_.empty()) {
			patrolIndex_ = (patrolIndex_ + 1) % patrolPoints_.size();
			waitRemainingSeconds_ = patrolWaitSeconds;
			return;
		}
	}

	const Vector3 direction = FollowPath(destination, patrolSpeed);
	if (Length(direction) > 0.0f) {
		FaceTowards(direction);
	}
}

void Enemy::UpdateAlert() {
	// 新しい音が聞こえたら、行き先をそこに変えて、時間を数え直す。
	Vector3 heardPoint;
	if (HearNoise(&heardPoint)) {
		alertPoint_ = heardPoint;
		alertRemainingSeconds_ = alertSeconds;
		path_.clear();
	}

	alertRemainingSeconds_ -= time_->GetDeltaTime();
	if (alertRemainingSeconds_ <= 0.0f) {
		state_ = EnemyState::Patrol;
		path_.clear();
		return;
	}

	const Vector3 position = GetOwner()->GetTransform().translation_;
	Vector3 toPoint = alertPoint_ - position;
	toPoint.y = 0.0f;
	if (Length(toPoint) <= kAlertArriveDistance) {
		// 着いたら、時間が過ぎるまでその場で見渡す。
		GetOwner()->GetTransform().rotation_.y += lookAroundSpeed * time_->GetDeltaTime();
		return;
	}

	if (path_.empty()) {
		path_ = navGrid_->FindPath(position, alertPoint_);
		nextPathIndex_ = 0;

		// たどり着けない場所なら、動かずに時間が過ぎるのを待つ。
		if (path_.empty()) {
			return;
		}
	}
	const Vector3 direction = FollowPath(alertPoint_, alertSpeed);
	if (Length(direction) > 0.0f) {
		FaceTowards(direction);
	}
}

bool Enemy::HearNoise(Vector3* position) const {
	if (noiseBoard_ == nullptr) {
		return false;
	}

	const Vector3 self = GetOwner()->GetTransform().translation_;
	bool isHeard = false;
	float nearestDistance = 0.0f;
	for (const NoiseBoard::Noise& noise : noiseBoard_->GetNoises()) {
		if (noise.source == GetOwner()) {
			continue;
		}
		Vector3 toNoise = noise.position - self;
		toNoise.y = 0.0f;
		const float distance = Length(toNoise);
		if (distance <= noise.radius && (!isHeard || distance < nearestDistance)) {
			isHeard = true;
			nearestDistance = distance;
			*position = noise.position;
		}
	}
	return isHeard;
}

void Enemy::SubmitVisionLines() const {
	const WorldTransform& transform = GetOwner()->GetTransform();
	const float yaw = transform.rotation_.y - kModelYawOffset;
	const Vector3 eye = transform.translation_ + Vector3{0.0f, eyeHeight, 0.0f};

	// 床に埋もれないように、少し浮かせて出す。
	const Vector3 lift = {0.0f, 0.1f, 0.0f};
	const Vector3 origin = transform.translation_ + lift;
	const Vector4 color = {1.0f, 0.9f, 0.2f, 1.0f};

	// 壁に当たる所で止めた扇の縁を、片側から順にたどる。
	Vector3 previous = origin;
	for (int i = 0; i <= kVisionSegments; i++) {
		const float angle = yaw - detectHalfAngle + detectHalfAngle * 2.0f * static_cast<float>(i) / static_cast<float>(kVisionSegments);
		const Vector3 direction = {std::sin(angle), 0.0f, std::cos(angle)};
		float length = detectDistance;
		RaycastHit hit;
		if (physicsQuery_->Raycast(eye, direction, detectDistance, sightLayerMask, &hit)) {
			length = hit.distance;
		}
		const Vector3 point = origin + direction * length;
		lineRenderer_->SubmitLine(previous, point, color, false);
		previous = point;
	}
	lineRenderer_->SubmitLine(previous, origin, color, false);
}

bool Enemy::CanDetectTarget() const {
	const WorldTransform& transform = GetOwner()->GetTransform();
	Vector3 toTarget = target_->GetTransform().translation_ - transform.translation_;
	toTarget.y = 0.0f;
	const float distance = Length(toTarget);
	if (distance > detectDistance) {
		return false;
	}

	const float yaw = transform.rotation_.y - kModelYawOffset;
	const Vector3 forward = {std::sin(yaw), 0.0f, std::cos(yaw)};
	if (distance >= kMinAimDistance && Dot(toTarget * (1.0f / distance), forward) < std::cos(detectHalfAngle)) {
		return false;
	}
	return HasSight();
}

void Enemy::SubmitPathLines() const {
	// 床に埋もれないように、少し浮かせて出す。
	const Vector3 lift = {0.0f, 0.1f, 0.0f};
	Vector3 start = GetOwner()->GetTransform().translation_ + lift;
	for (size_t i = nextPathIndex_; i < path_.size(); i++) {
		const Vector3 end = path_[i] + lift;
		lineRenderer_->SubmitLine(start, end, {0.2f, 1.0f, 0.3f, 1.0f}, false);
		start = end;
	}
}

bool Enemy::HasSight() const {
	const Vector3 eye = GetOwner()->GetTransform().translation_ + Vector3{0.0f, eyeHeight, 0.0f};
	Vector3 toTarget = target_->GetTransform().translation_ - GetOwner()->GetTransform().translation_;
	toTarget.y = 0.0f;
	const float distance = Length(toTarget);
	if (distance < kMinAimDistance) {
		return true;
	}
	return !physicsQuery_->Raycast(eye, toTarget * (1.0f / distance), distance, sightLayerMask, nullptr);
}

Vector3 Enemy::MoveAlongPath(const Vector3& goal) {
	const float deltaTime = time_->GetDeltaTime();
	const WorldTransform& transform = GetOwner()->GetTransform();

	repathRemainingSeconds_ -= deltaTime;
	if (repathRemainingSeconds_ <= 0.0f) {
		repathRemainingSeconds_ = repathSeconds;
		path_ = navGrid_->FindPath(transform.translation_, goal);
		nextPathIndex_ = 0;
	}

	return FollowPath(goal, chaseSpeed);
}

Vector3 Enemy::FollowPath(const Vector3& destination, float speed) {
	WorldTransform& transform = GetOwner()->GetTransform();

	// ジグザグに歩かないように、まっすぐ行ける先の点があれば手前の点を飛ばす。
	while (nextPathIndex_ + 1 < path_.size() && navGrid_->IsStraightWalkable(transform.translation_, path_[nextPathIndex_ + 1])) {
		nextPathIndex_++;
	}

	// 道順がないか使い切ったら、行き先へ直接向かう。
	Vector3 toDestination;
	while (true) {
		const bool hasPoint = nextPathIndex_ < path_.size();
		toDestination = (hasPoint ? path_[nextPathIndex_] : destination) - transform.translation_;
		toDestination.y = 0.0f;
		if (!hasPoint || Length(toDestination) > kArriveDistance) {
			break;
		}
		nextPathIndex_++;
	}

	const float distance = Length(toDestination);
	if (distance < kMinAimDistance) {
		return {};
	}
	const Vector3 direction = toDestination * (1.0f / distance);
	transform.translation_ += direction * std::min(speed * time_->GetDeltaTime(), distance);
	return direction;
}

void Enemy::FaceTowards(const Vector3& direction) {
	// Zの正の向きを0とした角度に、モデルのずれを足す。
	GetOwner()->GetTransform().rotation_.y = std::atan2(direction.x, direction.z) + kModelYawOffset;
}

void Enemy::UpdateDead() {
	GameObject* owner = GetOwner();
	if (ColliderComponent* collider = owner->GetComponent<ColliderComponent>()) {
		collider->SetEnabled(false);
	}
	if (RigidbodyComponent* rigidbody = owner->GetComponent<RigidbodyComponent>()) {
		rigidbody->SetEnabled(false);
	}

	deadSeconds_ += time_->GetDeltaTime();
	if (deadSeconds_ >= corpseSeconds) {
		owner->Destroy();
	}
}

void Enemy::Move(const Vector3& aimDirection, float targetDistance) {
	const float deltaTime = time_->GetDeltaTime();
	elapsedSeconds_ += deltaTime;

	const float noiseTime = elapsedSeconds_ * wanderFrequency;
	const Vector3 wander = {
	    PerlinNoise(noiseTime, noiseSeed_),
	    0.0f,
	    PerlinNoise(noiseTime, noiseSeed_ + kAxisRowOffset),
	};

	// 止まる距離のヒステリシス
	if (isChasing_) {
		isChasing_ = targetDistance > keepDistance;
	} else {
		isChasing_ = targetDistance > keepDistance + resumeMargin;
	}
	const float chase = isChasing_ ? chaseSpeed : 0.0f;

	const Vector3 velocity = aimDirection * chase + wander * wanderSpeed;
	GetOwner()->GetTransform().translation_ += velocity * deltaTime;
}
