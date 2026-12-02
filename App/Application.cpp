#include "Application.h"

using namespace KujataEngine;

Application::Application() : window_(kWindowTitle, kWindowWidth, kWindowHeight) {
	// ほかのモジュールより先に、今のフレームの秒数を測る。
	hub_.Add(&time_);

	// ウィンドウをModuleHubに入れると、閉じたときにループが終わる。
	hub_.Add(&window_);
	hub_.Add(&input_);
	hub_.Add(&gpu_);
	hub_.Add(&asset_);
	hub_.Add(&renderer_);

	// 線を描く工程と、粒子を動かして描く工程を、Rendererの登録口に足す。
	hub_.Add(&lineRendering_);
	hub_.Add(&particleRendering_);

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
	IPhysicsQuery* physicsQuery = static_cast<IPhysicsQuery*>(services.Get(kPhysicsQueryServiceName));
	gameScene_ = std::make_unique<GameScene>(sceneRunner_.GetScene(), assets, inputActions, time, window, lineRenderer, physicsQuery);
	gameScene_->Build();
}
