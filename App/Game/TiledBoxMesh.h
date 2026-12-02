#pragma once

#include "Core/Math/Vector3.h"
#include "Interface/AssetData.h"

/// <summary>
/// どの面にも画像が決まった長さごとに1枚並ぶようにUVを付けた、箱のメッシュを作る。
/// </summary>
class TiledBoxMesh {
public:
	/// <summary>
	/// 中心が原点で大きさがsizeの箱を作り、画像は一辺tileSizeごとに1枚並ぶ。
	/// </summary>
	static KujataEngine::MeshData Create(const KujataEngine::Vector3& size, float tileSize);
};
