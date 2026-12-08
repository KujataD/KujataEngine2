#include "AssetLibrary.h"

#include "AssetPath.h"
#include "CubeMesh.h"

#include <cstdio>
#include <cwctype>
#include <utility>

namespace KujataEngine {

/// <summary>
/// ファイルの拡張子を小文字にして返す。
/// </summary>
static std::wstring GetLowerExtension(const std::filesystem::path& filePath) {
	std::wstring extension = filePath.extension().wstring();
	for (wchar_t& character : extension) {
		character = static_cast<wchar_t>(std::towlower(character));
	}
	return extension;
}

// 画像の指定がない物に使う白い画像の番号。
static const uint32_t kWhiteTextureId = 1;

/// <summary>
/// 1x1の単色の画像を作る。
/// </summary>
static ImageData CreateOnePixelImage(uint8_t red, uint8_t green, uint8_t blue) {
	ImageMip mip;
	mip.width = 1;
	mip.height = 1;
	mip.rowPitch = 4;
	mip.pixels = { red, green, blue, 255 };

	ImageData image;
	image.mips.push_back(mip);
	return image;
}

void AssetLibrary::Initialize(const std::filesystem::path& dataDirectory) {
	dataDirectory_ = dataDirectory;

	// 0番は失敗したときの代わりなので、最初に作る。
	meshes_.push_back(CreateCubeMesh());
	images_.push_back(CreateOnePixelImage(255, 0, 255));

	images_.push_back(CreateOnePixelImage(255, 255, 255));

	// 音の0番は、波形のない何も鳴らない音にする。
	sounds_.push_back(SoundData());

	// 0番は、骨のないモデルが指す空の骨組み。
	skeletons_.push_back(SkeletonData());

	// 文字の0番は、何も描かない文字のない表。
	fonts_.push_back(FontData());
}

void AssetLibrary::AddMeshLoader(const std::wstring& extension, IMeshFileLoader* loader) {
	meshLoaders_[extension] = loader;
}

void AssetLibrary::AddTextureLoader(const std::wstring& extension, ITextureFileLoader* loader) {
	textureLoaders_[extension] = loader;
}

void AssetLibrary::AddSoundLoader(const std::wstring& extension, ISoundFileLoader* loader) {
	soundLoaders_[extension] = loader;
}

ModelHandles AssetLibrary::LoadModel(const std::string& utf8Path) {
	const std::filesystem::path filePath = (dataDirectory_ / MakePathFromUtf8(utf8Path)).lexically_normal();
	if (loadedModels_.count(filePath) > 0) {
		return loadedModels_[filePath];
	}

	const ModelHandles handles = ReadModelFile(filePath);
	loadedModels_[filePath] = handles;
	return handles;
}

TextureHandle AssetLibrary::LoadTexture(const std::string& utf8Path) {
	return LoadTextureFile((dataDirectory_ / MakePathFromUtf8(utf8Path)).lexically_normal());
}

SoundHandle AssetLibrary::LoadSound(const std::string& utf8Path) {
	const std::filesystem::path filePath = (dataDirectory_ / MakePathFromUtf8(utf8Path)).lexically_normal();
	if (loadedSounds_.count(filePath) > 0) {
		return loadedSounds_[filePath];
	}

	const SoundHandle handle = ReadSoundFile(filePath);
	loadedSounds_[filePath] = handle;
	return handle;
}

FontHandle AssetLibrary::LoadFont(const std::string& utf8Path) {
	const std::filesystem::path filePath = (dataDirectory_ / MakePathFromUtf8(utf8Path)).lexically_normal();
	if (loadedFonts_.count(filePath) > 0) {
		return loadedFonts_[filePath];
	}

	const FontHandle handle = ReadFontFile(filePath);
	loadedFonts_[filePath] = handle;
	return handle;
}

const FontData& AssetLibrary::GetFontData(FontHandle handle) {
	if (handle.id >= fonts_.size()) {
		return fonts_[0];
	}
	return fonts_[handle.id];
}

std::filesystem::path AssetLibrary::GetDataDirectory() {
	return dataDirectory_;
}

std::filesystem::path AssetLibrary::GetEngineResourcesDirectory() {
	// ゲームのデータと一緒にexeの隣へ配るので、データのフォルダの中に置く。
	return dataDirectory_ / L"EngineResources";
}

MeshHandle AssetLibrary::GetCubeMesh() {
	return MeshHandle();
}

TextureHandle AssetLibrary::GetWhiteTexture() {
	TextureHandle handle;
	handle.id = kWhiteTextureId;
	return handle;
}

MeshHandle AssetLibrary::AddMesh(const MeshData& mesh) {
	if (mesh.vertices.empty() || mesh.indices.empty()) {
		printf("空のメッシュは登録できないので、代わりの立方体を使います。\n");
		return MeshHandle();
	}

	for (uint32_t index : mesh.indices) {
		if (index >= mesh.vertices.size()) {
			printf("頂点の番号が範囲外なので、代わりの立方体を使います。\n");
			return MeshHandle();
		}
	}

	MeshHandle handle;
	handle.id = static_cast<uint32_t>(meshes_.size());
	meshes_.push_back(mesh);
	return handle;
}

uint32_t AssetLibrary::GetMeshCount() {
	return static_cast<uint32_t>(meshes_.size());
}

const MeshData& AssetLibrary::GetMeshData(MeshHandle handle) {
	if (handle.id >= meshes_.size()) {
		return meshes_[0];
	}
	return meshes_[handle.id];
}

const SkeletonData& AssetLibrary::GetSkeletonData(SkeletonHandle handle) {
	if (handle.id >= skeletons_.size()) {
		return skeletons_[0];
	}
	return skeletons_[handle.id];
}

uint32_t AssetLibrary::GetTextureCount() {
	return static_cast<uint32_t>(images_.size());
}

const ImageData& AssetLibrary::GetImageData(TextureHandle handle) {
	if (handle.id >= images_.size()) {
		return images_[0];
	}
	return images_[handle.id];
}

const SoundData& AssetLibrary::GetSoundData(SoundHandle handle) {
	if (handle.id >= sounds_.size()) {
		return sounds_[0];
	}
	return sounds_[handle.id];
}

ModelHandles AssetLibrary::ReadModelFile(const std::filesystem::path& filePath) {
	const std::wstring extension = GetLowerExtension(filePath);
	if (meshLoaders_.count(extension) == 0) {
		printf("対応していないモデルの形式なので、代わりの物を使います: %s\n", MakeUtf8FromPath(filePath).c_str());
		return ModelHandles();
	}

	LoadedModelFile loaded;
	if (!meshLoaders_[extension]->Load(filePath, &loaded)) {
		printf("モデルを読めなかったので、代わりの物を使います: %s\n", MakeUtf8FromPath(filePath).c_str());
		return ModelHandles();
	}

	ModelHandles handles;
	handles.mesh = AddMesh(loaded.mesh);
	if (!loaded.skeleton.bones.empty()) {
		handles.skeleton.id = static_cast<uint32_t>(skeletons_.size());
		skeletons_.push_back(std::move(loaded.skeleton));
	}

	// 画像の指定がないのは失敗ではないので、ピンクではなく白で描く。
	if (loaded.texturePath.empty()) {
		handles.texture = GetWhiteTexture();
		return handles;
	}

	handles.texture = LoadTextureFile(loaded.texturePath);
	return handles;
}

TextureHandle AssetLibrary::LoadTextureFile(const std::filesystem::path& filePath) {
	if (loadedTextures_.count(filePath) > 0) {
		return loadedTextures_[filePath];
	}

	const TextureHandle handle = ReadTextureFile(filePath);
	loadedTextures_[filePath] = handle;
	return handle;
}

TextureHandle AssetLibrary::ReadTextureFile(const std::filesystem::path& filePath) {
	const std::wstring extension = GetLowerExtension(filePath);
	if (textureLoaders_.count(extension) == 0) {
		printf("対応していない画像の形式なので、代わりの物を使います: %s\n", MakeUtf8FromPath(filePath).c_str());
		return TextureHandle();
	}

	ImageData image;
	if (!textureLoaders_[extension]->Load(filePath, &image)) {
		printf("画像を読めなかったので、代わりの物を使います: %s\n", MakeUtf8FromPath(filePath).c_str());
		return TextureHandle();
	}

	TextureHandle handle;
	handle.id = static_cast<uint32_t>(images_.size());
	images_.push_back(std::move(image));
	return handle;
}

SoundHandle AssetLibrary::ReadSoundFile(const std::filesystem::path& filePath) {
	const std::wstring extension = GetLowerExtension(filePath);
	if (soundLoaders_.count(extension) == 0) {
		printf("対応していない音の形式なので、鳴らさずに続けます: %s\n", MakeUtf8FromPath(filePath).c_str());
		return SoundHandle();
	}

	SoundData sound;
	if (!soundLoaders_[extension]->Load(filePath, &sound)) {
		printf("音を読めなかったので、鳴らさずに続けます: %s\n", MakeUtf8FromPath(filePath).c_str());
		return SoundHandle();
	}

	SoundHandle handle;
	handle.id = static_cast<uint32_t>(sounds_.size());
	sounds_.push_back(std::move(sound));
	return handle;
}

FontHandle AssetLibrary::ReadFontFile(const std::filesystem::path& filePath) {
	FontData font;
	std::filesystem::path texturePath;
	std::string errorMessage;
	if (!fontLoader_.Load(filePath, &font, &texturePath, &errorMessage)) {
		printf("文字の表を読めなかったので、文字を描かずに続けます: %s (%s)\n", MakeUtf8FromPath(filePath).c_str(), errorMessage.c_str());
		return FontHandle();
	}

	font.texture = LoadTextureFile(texturePath);

	FontHandle handle;
	handle.id = static_cast<uint32_t>(fonts_.size());
	fonts_.push_back(std::move(font));
	return handle;
}

} // namespace KujataEngine
