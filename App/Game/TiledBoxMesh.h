#pragma once

#include "Core/Math/Vector3.h"
#include "Interface/AssetData.h"

/// <summary>
/// 中心が原点で大きさがsizeの箱を作り、どの面にも画像が一辺tileSizeごとに1枚並ぶようにUVを付ける。
/// </summary>
KujataEngine::MeshData MakeTiledBoxMesh(const KujataEngine::Vector3& size, float tileSize);
