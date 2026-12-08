#include "Application.h"

#include "Game/SceneNames.h"

using namespace KujataEngine;

Application::Application() : window_(kWindowTitle, kWindowWidth, kWindowHeight) {
	// ほかのモジュールより先に、今のフレームの秒数を測る。
	hub_.Add(&time_);

	// ウィンドウをModuleHubに入れると、閉じたときにループが終わる。
	hub_.Add(&window_);
	hub_.Add(&input_);
	hub_.Add(&gpu_);
	hub_.Add(&asset_);
	hub_.Add(&audio_);
	hub_.Add(&renderer_);

	// 線を描く工程と、粒子を動かして描く工程を、Rendererの登録口に足す。
	hub_.Add(&lineRendering_);
	hub_.Add(&particleRendering_);

	// 自機の視界の外を暗くする、このゲームだけの工程を足す。
	hub_.Add(&visionShade_);

	// シーンやほかのモジュールが、フレームの中でimguiのウィンドウを組めるようにする。
	hub_.Add(&imguiModule_);
	hub_.Add(&sceneRunner_);
	hub_.Add(&physics_);

	// ターミナルに打ったコマンドを実行できるようにする。
	hub_.Add(&console_);

	hub_.SetSetup([this](ServiceRegistry& services) { BuildScene(services); });
}

void Application::Run() {
	hub_.Run();
}

void Application::BuildScene(ServiceRegistry& services) {
	IAssetLibrary* assets = static_cast<IAssetLibrary*>(services.Get(kAssetLibraryServiceName));
	IInputActions* inputActions = static_cast<IInputActions*>(services.Get(kInputActionsServiceName));
	ITime* time = static_cast<ITime*>(services.Get(kTimeServiceName));

	ILineRenderer* lineRenderer = static_cast<ILineRenderer*>(services.Get(kLineRendererServiceName));

	if (kBuildDemoScene) {
		IConsoleCommands* consoleCommands = static_cast<IConsoleCommands*>(services.Get(kConsoleCommandsServiceName));
		IParticleRenderer* particleRenderer = static_cast<IParticleRenderer*>(services.Get(kParticleRendererServiceName));
		demoScene_ = std::make_unique<DemoScene>(sceneRunner_.GetScene(), assets, inputActions, time, consoleCommands, lineRenderer, particleRenderer);
		demoScene_->Build();
		return;
	}

	IWindow* window = static_cast<IWindow*>(services.Get(kWindowServiceName));
	titleScene_.Setup(assets, inputActions, window);
	gameScene_.Setup(assets, inputActions, window);

	ISceneSwitcher* sceneSwitcher = static_cast<ISceneSwitcher*>(services.Get(kSceneSwitcherServiceName));
	sceneSwitcher->AddScene(SceneName::kTitle, [this](Scene* scene) { titleScene_.Build(scene); });
	sceneSwitcher->AddScene(SceneName::kGame, [this](Scene* scene) { gameScene_.Build(scene); });
	sceneSwitcher->AddScene(SceneName::kTutorial, [this](Scene* scene) { gameScene_.BuildTutorial(scene); });
	sceneSwitcher->ChangeScene(SceneName::kTitle);
}
