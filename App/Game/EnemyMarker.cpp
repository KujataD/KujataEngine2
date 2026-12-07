#include "EnemyMarker.h"

using namespace KujataEngine;


EnemyMarker::EnemyMarker(const Enemy* enemy, const PlayerVision* vision, const Listening* listening, MeshHandle mesh, TextureHandle texture) {
	enemy_ = enemy;
	vision_ = vision;
	listening_ = listening;
	mesh_ = mesh;
	texture_ = texture;
}

void EnemyMarker::Start() { health_ = GetOwner()->GetComponent<Health>(); }

void EnemyMarker::SubmitRender(IRenderQueue* renderQueue) {
	const Vector3 position = GetOwner()->GetTransform().translation_;
	const bool isVisible = vision_->IsVisible(position, kBodyRadius);
	if (!isVisible && !listening_->IsHeard(position)) {
		return;
	}

	// 見えていない敵の状態は分からないので、聞こえただけなら状態の色を出さない。
	Vector4 color = heardColor;
	if (isVisible) {
		color = patrolColor;
		if (enemy_->GetState() == EnemyState::Alert) {
			color = alertColor;
		} else if (enemy_->GetState() == EnemyState::Attack) {
			color = attackColor;
		}
	}
	const Matrix4x4 world = MakeAffineMatrix({size, size, size}, {}, position + Vector3{0.0f, height, 0.0f});
	renderQueue->Submit(mesh_, texture_, world, color, true);
}
