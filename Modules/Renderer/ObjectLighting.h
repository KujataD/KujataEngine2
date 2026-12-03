#pragma once

#include "Core/Math/Vector3.h"
#include "RenderQueue.h"

namespace KujataEngine {

/// <summary>
/// 光の定数バッファの中身で、Object3D.PS.hlslのLightDataと並びを合わせ、HLSLの16バイトの区切りに合うように詰め物を入れる。
/// </summary>
struct LightData {
	Vector3 direction;
	float intensity;
	Vector3 color;
	float padding1;
	Vector3 ambientColor;
	float padding2;
};
static_assert(sizeof(LightData) == 48, "LightDataの大きさが変わったらObject3D.PS.hlslも直す。");

/// <summary>
/// このフレームの光を、定数バッファへ書く形にまとめる。光がないフレームは、環境光だけになる。
/// </summary>
LightData MakeLightData(const RenderQueue& renderQueue);

} // namespace KujataEngine
