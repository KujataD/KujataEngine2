#include "NoiseBoard.h"

#include <algorithm>

using namespace KujataEngine;

void NoiseBoard::Emit(const Vector3& position, float radius, const GameObject* source) {
	if (radius <= 0.0f) {
		return;
	}
	noises_.push_back({position, radius, source, kLifeFrames});
}

void NoiseBoard::Update() {
	for (Noise& noise : noises_) {
		noise.framesLeft--;
	}
	std::erase_if(noises_, [](const Noise& noise) { return noise.framesLeft <= 0; });
}
