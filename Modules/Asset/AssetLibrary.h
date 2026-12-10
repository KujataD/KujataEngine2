#pragma once

#include "FontLoader.h"
#include "IMeshFileLoader.h"
#include "ISoundFileLoader.h"
#include "ITextureFileLoader.h"
#include "Interface/IAssetLibrary.h"

#include <deque>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace KujataEngine {

/// <summary>
/// 読み込んだデータをハンドルの番号で持ち、同じファイルは1回だけ読むクラス。
/// </summary>
class AssetLibrary : public IAssetLibrary {
public:
	/// <summary>
	/// データのフォルダを覚えて、0番の代わりの物と1番の白い画像を作る。
	/// </summary>
	void Initialize(const std::filesystem::path& dataDirectory);

	/// <summary>
	/// 小文字の拡張子に対応するモデルの読み込みを登録する。
	/// </summary>
	void AddMeshLoader(const std::wstring& extension, IMeshFileLoader* loader);

	/// <summary>
	/// 小文字の拡張子に対応する画像の読み込みを登録する。
	/// </summary>
	void AddTextureLoader(const std::wstring& extension, ITextureFileLoader* loader);

	/// <summary>
	/// 小文字の拡張子に対応する音の読み込みを登録する。
	/// </summary>
	void AddSoundLoader(const std::wstring& extension, ISoundFileLoader* loader);

	ModelHandles LoadModel(const std::string& utf8Path) override;
	TextureHandle LoadTexture(const std::string& utf8Path) override;
	SoundHandle LoadSound(const std::string& utf8Path) override;
	FontHandle LoadFont(const std::string& utf8Path) override;
	const FontData& GetFontData(FontHandle handle) override;
	std::filesystem::path GetDataDirectory() override;
	std::filesystem::path GetEngineResourcesDirectory() override;
	MeshHandle GetCubeMesh() override;
	TextureHandle GetWhiteTexture() override;
	MeshHandle AddMesh(const MeshData& mesh) override;

	uint32_t GetMeshCount() override;
	const MeshData& GetMeshData(MeshHandle handle) override;
	const SkeletonData& GetSkeletonData(SkeletonHandle handle) override;
	uint32_t GetTextureCount() override;
	const ImageData& GetImageData(TextureHandle handle) override;
	const SoundData& GetSoundData(SoundHandle handle) override;

private:
	ModelHandles ReadModelFile(const std::filesystem::path& filePath);
	TextureHandle LoadTextureFile(const std::filesystem::path& filePath);
	TextureHandle ReadTextureFile(const std::filesystem::path& filePath);
	SoundHandle ReadSoundFile(const std::filesystem::path& filePath);
	FontHandle ReadFontFile(const std::filesystem::path& filePath);

	std::filesystem::path dataDirectory_;

	// ハンドルの番号がそのまま配列の番号になる。
	std::vector<MeshData> meshes_;
	std::vector<ImageData> images_;
	std::vector<SkeletonData> skeletons_;

	// 鳴っている間は波形を読まれ続けるので、終了まで消さない。
	std::vector<SoundData> sounds_;

	// TextRendererが参照を持ち続けるので、足しても場所が動かないdequeにする。
	std::deque<FontData> fonts_;
	FontLoader fontLoader_;

	std::map<std::wstring, IMeshFileLoader*> meshLoaders_;
	std::map<std::wstring, ITextureFileLoader*> textureLoaders_;
	std::map<std::wstring, ISoundFileLoader*> soundLoaders_;

	// 失敗も覚えるので、同じファイルのログは1回だけ出る。
	std::map<std::filesystem::path, ModelHandles> loadedModels_;
	std::map<std::filesystem::path, TextureHandle> loadedTextures_;
	std::map<std::filesystem::path, SoundHandle> loadedSounds_;
	std::map<std::filesystem::path, FontHandle> loadedFonts_;
};

} // namespace KujataEngine
