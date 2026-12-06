#pragma once

#include "Core/Math/Vector3.h"
#include "SceneGraph/Component.h"

#include <vector>

namespace KujataEngine {
class GameObject;
}

/// <summary>
/// 銃声や足音を、聞こえる範囲の円として集める部品。音を立てた側がEmitし、敵がGetNoisesで聞く。
/// 音は2フレーム残るので、Updateの順で後ろにいる物にも前にいる物にも聞こえる。
/// </summary>
class NoiseBoard : public KujataEngine::Component {
public:
	struct Noise {
		KujataEngine::Vector3 position;

		// 音が聞こえる、水平の距離。
		float radius;

		// 音を立てた物で、自分の音を聞かないために覚える。
		const KujataEngine::GameObject* source;

		int framesLeft;
	};

	/// <summary>
	/// 音を1つ足す。radiusが0以下なら何もしない。
	/// </summary>
	void Emit(const KujataEngine::Vector3& position, float radius, const KujataEngine::GameObject* source);

	const std::vector<Noise>& GetNoises() const { return noises_; }

	void Update() override;

private:
	static constexpr int kLifeFrames = 2;

	std::vector<Noise> noises_;
};
