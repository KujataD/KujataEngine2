#pragma once

#include "Physics/ColliderComponent.h"
#include "PlayerVision.h"
#include "SceneGraph/Component.h"

/// <summary>
/// 付いている物の当たり判定が、自機の視界にまったく入っていない間、見た目を描かないようにする。動きと当たり判定は止めない。
/// </summary>
class HiddenOutsideVision : public KujataEngine::Component {
public:
	/// <summary>
	/// rendererは見た目を描く部品で、視界の外にいる間は止める。
	/// </summary>
	HiddenOutsideVision(const PlayerVision* vision, const KujataEngine::ColliderComponent* collider, KujataEngine::Component* renderer);

	void Update() override;

private:
	const PlayerVision* vision_;
	const KujataEngine::ColliderComponent* collider_;
	KujataEngine::Component* renderer_;
};
