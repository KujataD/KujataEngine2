#include "Weapon.h"

#include "Bullet.h"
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

bool Weapon::TryFire(const Vector3& direction) {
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

	const Vector3 muzzleOffset = direction * muzzleDistance + Vector3{0.0f, muzzleHeight, 0.0f};

	audio_->Play(fireSound, fireVolume);

	GameObject* bullet = GetScene()->CreateGameObject();
	bullet->SetLayer(bulletLayer);
	bullet->GetTransform().translation_ = GetOwner()->GetTransform().translation_ + muzzleOffset;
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
	return true;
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
