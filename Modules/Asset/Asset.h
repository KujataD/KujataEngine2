#pragma once

#include "AssetLibrary.h"
#include "AssimpMeshLoader.h"
#include "Core/IModule.h"
#include "MediaFoundationSoundLoader.h"
#include "ObjMeshLoader.h"
#include "WavSoundLoader.h"
#include "WicTextureLoader.h"

namespace KujataEngine {

/// <summary>
/// ファイルの読み込みの準備をして、AssetLibraryを他のモジュールへ渡すモジュール。
/// </summary>
class Asset : public IModule {
public:
	std::vector<std::string> GetProvidedServices() override;
	void Startup(ServiceRegistry& services, FrameLoop& frameLoop) override;
	void Shutdown() override;

private:
	AssetLibrary library_;
	ObjMeshLoader objMeshLoader_;
	AssimpMeshLoader assimpMeshLoader_;
	WicTextureLoader wicTextureLoader_;
	WavSoundLoader wavSoundLoader_;
	MediaFoundationSoundLoader mediaFoundationSoundLoader_;
	bool hasInitializedCom_ = false;
};

} // namespace KujataEngine
