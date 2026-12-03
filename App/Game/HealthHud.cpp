#include "HealthHud.h"

#include "Health.h"
#include "Renderer/SpriteRenderer.h"

#include <initializer_list>

using namespace KujataEngine;

HealthHud::HealthHud(const Health* health, SpriteRenderer* back, SpriteRenderer* fill) {
	health_ = health;
	back_ = back;
	fill_ = fill;
}

void HealthHud::Start() {
	// 画面の大きさが変わっても左下に残るように、左下の角を基準に置く。中身は左端を止めて右から縮める。画面はYが下向き。
	for (SpriteRenderer* sprite : {back_, fill_}) {
		sprite->anchor = {0.0f, 1.0f};
		sprite->pivot = {0.0f, 1.0f};
		sprite->position = {margin.x, -margin.y};
		sprite->size = barSize;
	}
	back_->color = backColor;
	fill_->color = fillColor;
}

void HealthHud::Update() {
	const int maxHp = health_->GetMaxHP();
	const float ratio = maxHp > 0 ? static_cast<float>(health_->GetHP()) / static_cast<float>(maxHp) : 0.0f;
	fill_->size = {barSize.x * ratio, barSize.y};
}
