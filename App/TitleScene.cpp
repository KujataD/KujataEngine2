#include "TitleScene.h"

#include "Game/TitleRule.h"

using namespace KujataEngine;

void TitleScene::Setup(IAssetLibrary* assets, IInputActions* inputActions, IWindow* window) {
	window_ = window;

	// GPUへの転送は起動のときの1回だけなので、Buildではなくここで読む。
	playerModel_ = assets->LoadModel("Models/tori/tori.obj");
	font_ = &assets->GetFontData(assets->LoadFont("Fonts/YuseiMagic.json"));
	TitleRule::RegisterActions(inputActions);
}

void TitleScene::Build(Scene* scene) {
	// ゲームで隠したカーソルを、タイトルでは見せる。
	window_->SetCursorVisible(true);

	GameObject* light = scene->CreateGameObject();
	light->GetTransform().rotation_ = {0.9f, -0.5f, 0.0f};
	light->AddComponent<DirectionalLight>();

	// タイトルの画像がまだないので、自機のモデルを正面から映す。
	GameObject* model = scene->CreateGameObject();
	model->AddComponent<MeshRenderer>(playerModel_.mesh, playerModel_.texture);

	GameObject* camera = scene->CreateGameObject();
	camera->GetTransform().translation_ = cameraPosition;
	camera->AddComponent<Camera>();

	GameObject* guide = scene->CreateGameObject();
	TextRenderer* guideText = guide->AddComponent<TextRenderer>(*font_);
	guideText->text = "EnterかSpaceで開始\nTでチュートリアル";
	guideText->anchor = {0.5f, 1.0f};
	guideText->pivot = {0.5f, 1.0f};
	guideText->position = {0.0f, -60.0f};
	guideText->fontSize = 40.0f;

	GameObject* titleRule = scene->CreateGameObject();
	titleRule->AddComponent<TitleRule>();
}
