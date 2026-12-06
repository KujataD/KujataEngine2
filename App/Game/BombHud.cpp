#include "BombHud.h"

#include "BombObjective.h"
#include "Renderer/SpriteRenderer.h"

#include <initializer_list>

using namespace KujataEngine;

BombHud::BombHud(const BombObjective* objective, SpriteRenderer* back, SpriteRenderer* fill) {
	objective_ = objective;
	back_ = back;
	fill_ = fill;
}

void BombHud::Start() {
	// 画面の大きさが変わっても上の中央に残るように、上の中央を基準に置く。中身は左端を止めて右から縮める。画面はYが下向き。
	for (SpriteRenderer* sprite : {back_, fill_}) {
		sprite->anchor = {0.5f, 0.0f};
		sprite->pivot = {0.5f, 0.0f};
		sprite->position = {0.0f, marginTop};
		sprite->size = {0.0f, 0.0f};
	}
	fill_->pivot = {0.0f, 0.0f};
	fill_->position = {-barSize.x * 0.5f, marginTop};
	back_->color = backColor;
}

void BombHud::Update() {
	const BombObjective::Phase phase = objective_->GetPhase();
	float ratio = 0.0f;
	bool isVisible = true;
	if (phase == BombObjective::Phase::Planting) {
		ratio = objective_->GetPlantRatio();
		fill_->color = plantColor;
	} else if (phase == BombObjective::Phase::Planted) {
		ratio = objective_->GetFuseRatio();
		fill_->color = fuseColor;
	} else {
		isVisible = false;
	}

	back_->size = isVisible ? barSize : Vector2{0.0f, 0.0f};
	fill_->size = isVisible ? Vector2{barSize.x * ratio, barSize.y} : Vector2{0.0f, 0.0f};
}
