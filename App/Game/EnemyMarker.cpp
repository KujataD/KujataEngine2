#include "EnemyMarker.h"

#include "Core/Math/Matrix4x4.h"
#include "Interface/IRenderQueue.h"
#include "SceneGraph/GameObject.h"

using namespace KujataEngine;

EnemyMarker::EnemyMarker(const Enemy* enemy, const PlayerVision* vision, MeshHandle mesh, TextureHandle texture) {
	enemy_ = enemy;
	vision_ = vision;
	mesh_ = mesh;
	texture_ = texture;
}

void EnemyMarker::Start() {
	health_ = GetOwner()->GetComponent<Health>();
}

void EnemyMarker::SubmitRender(IRenderQueue* renderQueue) {
	if (health_ != nullptr && !health_->IsAlive()) {
		return;
	}
	const Vector3 position = GetOwner()->GetTransform().translation_;
	if (!vision_->IsVisible(position, kBodyRadius)) {
		return;
	}

	Vector4 color = patrolColor;
	if (enemy_->GetState() == EnemyState::Alert) {
		color = alertColor;
	} else if (enemy_->GetState() == EnemyState::Attack) {
		color = attackColor;
	}
	const Matrix4x4 world = MakeAffineMatrix({size, size, size}, {}, position + Vector3{0.0f, height, 0.0f});
	renderQueue->Submit(mesh_, texture_, world, color, true);
}
