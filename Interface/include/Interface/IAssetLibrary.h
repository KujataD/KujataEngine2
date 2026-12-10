#pragma once

#include "Interface/AssetData.h"
#include "Interface/AssetHandle.h"
#include "Interface/FontData.h"

#include <cstdint>
#include <filesystem>
#include <string>

namespace KujataEngine {

// ServiceRegistryに登録するときの名前。
const char* const kAssetLibraryServiceName = "AssetLibrary";

/// <summary>
/// ファイルから読んだデータをハンドルで受け渡すための窓口。
/// </summary>
class IAssetLibrary {
public:
	// Component::GetServiceが型から引く名前。
	static inline const char* const kServiceName = kAssetLibraryServiceName;

	virtual ~IAssetLibrary() = default;

	/// <summary>
	/// ゲームのデータがあるフォルダを返し、ゲームが自分の設定のファイルを読み書きする場所に使う。
	/// </summary>
	virtual std::filesystem::path GetDataDirectory() = 0;

	/// <summary>
	/// シェーダーなど、エンジンが既定で使うリソースを置くフォルダを返す。
	/// </summary>
	virtual std::filesystem::path GetEngineResourcesDirectory() = 0;

	/// <summary>
	/// データのフォルダからの相対パスでモデルを読み、読めなければ代わりの物を返す。
	/// </summary>
	virtual ModelHandles LoadModel(const std::string& utf8Path) = 0;

	/// <summary>
	/// データのフォルダからの相対パスで画像を読み、読めなければ代わりの物を返す。
	/// </summary>
	virtual TextureHandle LoadTexture(const std::string& utf8Path) = 0;

	/// <summary>
	/// データのフォルダからの相対パスで音を読み、読めなければ何も鳴らない音を返す。
	/// </summary>
	virtual SoundHandle LoadSound(const std::string& utf8Path) = 0;

	/// <summary>
	/// データのフォルダからの相対パスで文字の表のJSONを読み、その横の画像も読む。読めなければ文字のない物を返す。
	/// </summary>
	virtual FontHandle LoadFont(const std::string& utf8Path) = 0;

	/// <summary>
	/// 文字の画像と表を返し、範囲外のハンドルなら0番を返す。返した参照は終了まで使える。
	/// </summary>
	virtual const FontData& GetFontData(FontHandle handle) = 0;

	/// <summary>
	/// 立方体のメッシュを返す。
	/// </summary>
	virtual MeshHandle GetCubeMesh() = 0;

	/// <summary>
	/// 画像の指定がない物に使う、白い1x1の画像を返す。
	/// </summary>
	virtual TextureHandle GetWhiteTexture() = 0;

	/// <summary>
	/// コードで作ったメッシュを登録し、不正なデータなら代わりの物を返す。
	/// </summary>
	virtual MeshHandle AddMesh(const MeshData& mesh) = 0;

	// Rendererが転送のために読む。

	/// <summary>
	/// 登録されているメッシュの数を返す。
	/// </summary>
	virtual uint32_t GetMeshCount() = 0;

	/// <summary>
	/// メッシュのデータを返し、範囲外のハンドルなら0番を返す。
	/// </summary>
	virtual const MeshData& GetMeshData(MeshHandle handle) = 0;

	/// <summary>
	/// 骨の親子のデータを返し、範囲外のハンドルなら骨のない0番を返す。
	/// </summary>
	virtual const SkeletonData& GetSkeletonData(SkeletonHandle handle) = 0;

	/// <summary>
	/// 登録されている画像の数を返す。
	/// </summary>
	virtual uint32_t GetTextureCount() = 0;

	/// <summary>
	/// 画像のデータを返し、範囲外のハンドルなら0番を返す。
	/// </summary>
	virtual const ImageData& GetImageData(TextureHandle handle) = 0;

	// Audioが鳴らすために読む。

	/// <summary>
	/// 音のデータを返し、範囲外のハンドルなら0番を返す。
	/// </summary>
	virtual const SoundData& GetSoundData(SoundHandle handle) = 0;
};

} // namespace KujataEngine
