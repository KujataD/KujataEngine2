#pragma once

#include "Asset/Asset.h"
#include "Audio/Audio.h"
#include "Console/Console.h"
#include "Core/ModuleHub.h"
#include "Core/ServiceRegistry.h"
#include "DemoScene.h"
#include "GameScene.h"
#include "Gpu/Gpu.h"
#include "ImGuiModule/ImGuiModule.h"
#include "Input/Input.h"
#include "LineRendering/LineRendering.h"
#include "ParticleRendering/ParticleRendering.h"
#include "Physics/Physics.h"
#include "Rendering/VisionShadePass.h"
#include "Renderer/Renderer.h"
#include "SceneRunner/SceneRunner.h"
#include "TitleScene.h"
#include "Time/Time.h"
#include "Window/Window.h"

#include <memory>

/// <summary>
/// エンジンのモジュールを並べてつなぎ、起動の後にゲームかデモのシーンを組んで、ウィンドウが閉じるまで動かす。
/// </summary>
class Application {
public:
	Application();

	/// <summary>
	/// ウィンドウが閉じるか終了が頼まれるまで、毎フレームの処理を回す。
	/// </summary>
	void Run();

private:
	// trueでゲームの代わりにデモのシーンを組む。
	static constexpr bool kBuildDemoScene = false;

	// ウィンドウの題と、中の大きさで、単位はピクセル。
	static constexpr const wchar_t* kWindowTitle = L"LE2B_03_オオツカ_ダイチ";
	static constexpr int kWindowWidth = 1280;
	static constexpr int kWindowHeight = 720;

	/// <summary>
	/// Assetなどの起動が終わった後に呼ばれ、シーンを組む。
	/// </summary>
	void BuildScene(KujataEngine::ServiceRegistry& services);

	KujataEngine::ModuleHub hub_;

	// モジュールは、ここに並べた順に作ってModuleHubへ入れる。起動の順は依存から決まる。
	KujataEngine::Time time_;
	KujataEngine::Window window_;
	KujataEngine::Input input_;
	KujataEngine::Gpu gpu_;
	KujataEngine::Asset asset_;
	KujataEngine::Audio audio_;
	KujataEngine::Renderer renderer_;
	KujataEngine::LineRendering lineRendering_;
	KujataEngine::ParticleRendering particleRendering_;
	VisionShadePass visionShade_;
	KujataEngine::ImGuiModule imguiModule_;
	KujataEngine::SceneRunner sceneRunner_;
	KujataEngine::Physics physics_;
	KujataEngine::Console console_;

	// 切り替えのたびに物を置くので、アプリが動く間は残す。
	TitleScene titleScene_;
	GameScene gameScene_;

	// デモのシーンで、デモを組んだときだけ作る。
	std::unique_ptr<DemoScene> demoScene_;
};
