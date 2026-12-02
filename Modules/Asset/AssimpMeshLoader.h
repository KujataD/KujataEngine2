#pragma once

#include "IMeshFileLoader.h"

namespace KujataEngine {

/// <summary>
/// assimpでモデルのファイルを読み、メッシュと画像の名前と骨の親子を取り出すクラス。.fbxに使う。
/// ファイルの中のメッシュは1つにまとめ、頂点はファイルに保存された姿勢での、モデルの空間の位置にする。
/// </summary>
class AssimpMeshLoader : public IMeshFileLoader {
public:
	bool Load(const std::filesystem::path& filePath, LoadedModelFile* result) override;
};

} // namespace KujataEngine
