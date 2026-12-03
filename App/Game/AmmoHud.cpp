#include "AmmoHud.h"

#include "Renderer/SpriteRenderer.h"
#include "SceneGraph/GameObject.h"
#include "Weapon.h"

using namespace KujataEngine;

AmmoHud::AmmoHud(const Weapon* weapon, const std::vector<SpriteRenderer*>& bullets) {
	weapon_ = weapon;
	bullets_ = bullets;
}

void AmmoHud::Start() {
	// 画面の大きさが変わっても右下に残るように、右下の角を基準に置く。画面はYが下向き。
	const int count = static_cast<int>(bullets_.size());
	for (int i = 0; i < count; i++) {
		SpriteRenderer* bullet = bullets_[i];
		const int indexFromBottom = count - 1 - i;
		bullet->anchor = {1.0f, 1.0f};
		bullet->pivot = {1.0f, 1.0f};
		bullet->position = {-margin.x, -margin.y - static_cast<float>(indexFromBottom) * (bulletSize.y + bulletGap)};
		bullet->size = bulletSize;
		bullet->color = bulletColor;
	}
}

void AmmoHud::Update() {
	// 撃った分だけ上から消すので、上から数えて空いた数より下の弾を出す。
	const int count = static_cast<int>(bullets_.size());
	const int emptyCount = count - weapon_->GetAmmo();
	for (int i = 0; i < count; i++) {
		bullets_[i]->GetOwner()->SetActive(i >= emptyCount);
	}
}
