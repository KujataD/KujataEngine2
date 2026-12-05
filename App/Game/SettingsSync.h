#pragma once

#include "SceneGraph/Component.h"

#include <functional>

/// <summary>
/// 調整中の値がすぐ効くように、毎フレーム設定を部品へ写す。
/// 同じGameObjectのほかの部品より先に付けると、そのフレームのうちに効く。GameObjectと一緒に消えるので、消えた部品へは写さない。
/// </summary>
class SettingsSync : public KujataEngine::Component {
public:
	void Update() override {
		if (apply) {
			apply();
		}
	}

	// 設定を部品へ写す処理。
	std::function<void()> apply;
};
