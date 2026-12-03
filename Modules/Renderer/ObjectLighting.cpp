#include "ObjectLighting.h"

namespace KujataEngine {

// 光が当たらない面にも足す明るさ。
static const Vector3 kAmbientColor = {0.3f, 0.3f, 0.3f};

LightData MakeLightData(const RenderQueue& renderQueue) {
	// 光がないフレームは強さを0のままにするので、環境光だけで描かれる。
	LightData lightData = {};
	if (renderQueue.HasDirectionalLight()) {
		const DirectionalLightData& light = renderQueue.GetDirectionalLight();
		lightData.direction = light.direction;
		lightData.color = light.color;
		lightData.intensity = light.intensity;
	}
	lightData.ambientColor = kAmbientColor;
	return lightData;
}

} // namespace KujataEngine
