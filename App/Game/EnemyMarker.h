#pragma once

#include "Enemy.h"
#include "Health.h"
#include "KujataEngine.h"
#include "Listening.h"
#include "PlayerVision.h"

/// <summary>
/// 敵の頭の上に、床と平行な板で目の画像を出し、敵の状態を色で見せる。自機の視界に入っている敵の分だけ出す。
/// </summary>
class EnemyMarker : public KujataEngine::Component, public KujataEngine::IRenderable {
public:
	/// <summary>
	/// meshは床と平行な1x1の板で、textureは目の画像。
	/// </summary>
	EnemyMarker(const Enemy* enemy, const PlayerVision* vision, const Listening* listening, KujataEngine::MeshHandle mesh, KujataEngine::TextureHandle texture);

	void Start() override;
	void SubmitRender(KujataEngine::IRenderQueue* renderQueue) override;

	// 足元から板までの高さと、板の一辺の長さ。
	float height = 2.4f;
	float size = 0.8f;

	// 状態ごとの色。
	KujataEngine::Vector4 patrolColor = {0.75f, 0.75f, 0.75f, 1.0f};
	KujataEngine::Vector4 alertColor = {1.0f, 0.85f, 0.1f, 1.0f};
	KujataEngine::Vector4 attackColor = {1.0f, 0.15f, 0.1f, 1.0f};
	KujataEngine::Vector4 heardColor = {0.4f, 0.7f, 1.0f, 1.0f};

private:
	// 視界に入っているかを調べるときの、敵の体の半径。
	static constexpr float kBodyRadius = 0.3f;

	const Enemy* enemy_;
	const PlayerVision* vision_;
	KujataEngine::MeshHandle mesh_;
	KujataEngine::TextureHandle texture_;
	const Health* health_ = nullptr;
	const Listening* listening_;
};
