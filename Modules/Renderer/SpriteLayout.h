#pragma once

#include "Core/Math/Matrix4x4.h"
#include "Core/Math/Vector2.h"
#include "Interface/IRenderQueue.h"

namespace KujataEngine {

/// <summary>
/// 左上が(0,0)、右下が(1,1)の四角形を、大きさscreenSizeの画面の中の画像の位置へ移す行列を作る。
/// </summary>
Matrix4x4 MakeSpriteMatrix(const SpriteData& sprite, const Vector2& screenSize);

/// <summary>
/// UVに掛ける行列を、拡大、Z回転、移動の順で作る。rotationの単位はラジアン。
/// </summary>
Matrix4x4 MakeSpriteUVTransform(const Vector2& offset, const Vector2& scale, float rotation);

} // namespace KujataEngine
