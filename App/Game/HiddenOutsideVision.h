#pragma once

#include "Physics/ColliderComponent.h"
#include "PlayerVision.h"
#include "Renderer/MeshRenderer.h"
#include "SceneGraph/Component.h"

/// <summary>
/// 付いている物の当たり判定が、自機の視界にまったく入っていない間、見た目を描かないようにする。動きと当たり判定は止めない。
/// </summary>
class HiddenOutsideVision : public KujataEngine::Component {
public:
	HiddenOutsideVision(const PlayerVision* vision, const KujataEngine::ColliderComponent* collider, KujataEngine::MeshRenderer* renderer);

	void Update() override;

private:
	const PlayerVision* vision_;
	const KujataEngine::ColliderComponent* collider_;
	KujataEngine::MeshRenderer* renderer_;
};
