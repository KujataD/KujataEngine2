#include "TitleScene.h"

#include "Game/TitleRule.h"
#include "Renderer/Camera.h"
#include "Renderer/DirectionalLight.h"
#include "Renderer/MeshRenderer.h"

using namespace KujataEngine;

void TitleScene::Setup(IAssetLibrary* assets, IInputActions* inputActions) {
	// GPUへの転送は起動のときの1回だけなので、Buildではなくここで読む。
	playerModel_ = assets->LoadModel("Models/tori/tori.obj");
	TitleRule::RegisterActions(inputActions);
}

void TitleScene::Build(Scene* scene) {
	GameObject* light = scene->CreateGameObject();
	light->GetTransform().rotation_ = {0.9f, -0.5f, 0.0f};
	light->AddComponent(new DirectionalLight());

	// タイトルの画像がまだないので、自機のモデルを正面から映す。
	GameObject* model = scene->CreateGameObject();
	model->AddComponent(new MeshRenderer(playerModel_.mesh, playerModel_.texture));

	GameObject* camera = scene->CreateGameObject();
	camera->GetTransform().translation_ = cameraPosition;
	camera->AddComponent(new Camera());

	GameObject* titleRule = scene->CreateGameObject();
	titleRule->AddComponent(new TitleRule());
}
