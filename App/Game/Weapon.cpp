#include "Weapon.h"

#include "Bullet.h"
#include "HeldModelRenderer.h"
#include "NoiseBoard.h"
#include "Core/Math/Matrix4x4.h"
#include "SceneGraph/GameObject.h"
#include "SceneGraph/Scene.h"
#include "Physics/ColliderComponent.h"
#include "Renderer/MeshRenderer.h"

using namespace KujataEngine;

Weapon::Weapon(MeshHandle bulletMesh, TextureHandle bulletTexture) {
	bulletMesh_ = bulletMesh;
	bulletTexture_ = bulletTexture;
}

void Weapon::Start() {
	time_ = GetService<ITime>();
	audio_ = GetService<IAudio>();
	physicsQuery_ = GetService<IPhysicsQuery>();

	// 作った後で弾倉の大きさを変えられるように、全部付け終わってから詰める。
	ammo_ = magazineSize;
}

void Weapon::Update() {
	const float deltaTime = time_->GetDeltaTime();
	if (cooldownSeconds_ > 0.0f) {
		cooldownSeconds_ -= deltaTime;
	}

	if (IsReloading()) {
		reloadRemainingSeconds_ -= deltaTime;
		if (!IsReloading()) {
			ammo_ = magazineSize;
			audio_->Play(reloadEndSound, reloadVolume);
		} else if (!hasPlayedReloadMidSound_ && GetReloadProgress() >= reloadMidSoundTiming) {
			hasPlayedReloadMidSound_ = true;
			audio_->Play(reloadMidSound, reloadVolume);
		}
	}
}

bool Weapon::TryFire(const Vector3& target) {
	if (cooldownSeconds_ > 0.0f || IsReloading()) {
		return false;
	}

	const bool hasMagazine = magazineSize > 0;
	if (hasMagazine && ammo_ <= 0) {
		StartReload();
		return false;
	}

	// 余った分を足すと、フレームの長さによらず同じ間隔で撃てる。
	cooldownSeconds_ += interval;
	if (hasMagazine) {
		ammo_--;
	}

	audio_->Play(fireSound, fireVolume);
	if (noiseBoard != nullptr) {
		noiseBoard->Emit(GetOwner()->GetTransform().translation_, noiseRadius, GetOwner());
	}

	Vector3 origin;
	Vector3 direction;
	AimFromMuzzle(target, &origin, &direction);
	SpawnBullet(origin, direction);
	return true;
}

void Weapon::AimFromMuzzle(const Vector3& target, Vector3* origin, Vector3* direction) const {
	const Vector3 position = GetOwner()->GetTransform().translation_;
	Vector3 muzzle = position;
	gun->GetMuzzlePosition(&muzzle);

	// 体の中心から銃口の高さで見て、銃口と狙う点がどちらにあるかを調べる。
	const Vector3 center = {position.x, muzzle.y, position.z};
	const Vector3 toMuzzle = muzzle - center;
	Vector3 toTarget = target - center;
	toTarget.y = 0.0f;

	// 狙う点が銃口の近くか手前にあると、弾が横や後ろへ飛ぶので、体の中心から見た向きにする。
	Vector3 aim = target - muzzle;
	aim.y = 0.0f;
	if (Length(toTarget) < Length({toMuzzle.x, 0.0f, toMuzzle.z}) + kMinMuzzleAimDistance) {
		aim = toTarget;
	}
	*direction = Normalize(aim);
	*origin = muzzle;

	// 銃口が壁の向こうや相手の中へ出ていると素通りするので、体の中心との間に何かあれば、そこから出す。
	const float reach = Length(toMuzzle);
	RaycastHit hit;
	if (reach > 0.0f && physicsQuery_->Raycast(center, toMuzzle * (1.0f / reach), reach, targetLayerMask, &hit)) {
		*origin = hit.point;
	}
}

void Weapon::SpawnBullet(const Vector3& origin, const Vector3& direction) {
	GameObject* bullet = GetScene()->CreateGameObject();
	bullet->SetLayer(bulletLayer);
	bullet->GetTransform().translation_ = origin;
	bullet->GetTransform().scale_ = {bulletScale, bulletScale, bulletScale};

	// 光る弾なので、影の面が暗くならないように、光の計算をしない。
	MeshRenderer* renderer = bullet->AddComponent<MeshRenderer>(bulletMesh_, bulletTexture_);
	renderer->tint = bulletTint;
	renderer->isUnlit = true;

	// 重なりだけを知りたいので、トリガーにする。
	SphereColliderComponent* collider = bullet->AddComponent<SphereColliderComponent>();
	collider->SetTrigger(true);
	collider->SetCollisionMask(targetLayerMask);

	Bullet* bulletComponent = bullet->AddComponent<Bullet>(direction * bulletSpeed);
	bulletComponent->damage = bulletDamage;
	bulletComponent->tracerColor = bulletTint;
	bulletComponent->tracerWidth = bulletScale * tracerWidthRatio;
	bulletComponent->hitCounter = hitCount_;
}

void Weapon::StartReload() {
	if (magazineSize <= 0 || ammo_ >= magazineSize || IsReloading()) {
		return;
	}

	// 待つ時間がなければ、待たずに詰めて、詰め終わった音だけ鳴らす。
	if (reloadSeconds <= 0.0f) {
		ammo_ = magazineSize;
		audio_->Play(reloadEndSound, reloadVolume);
		return;
	}
	reloadRemainingSeconds_ = reloadSeconds;
	hasPlayedReloadMidSound_ = false;
	audio_->Play(reloadStartSound, reloadVolume);
}

float Weapon::GetReloadProgress() const {
	if (!IsReloading() || reloadSeconds <= 0.0f) {
		return 0.0f;
	}
	return 1.0f - reloadRemainingSeconds_ / reloadSeconds;
}
