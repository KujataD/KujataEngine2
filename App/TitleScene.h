#pragma once

#include "Core/Math/Vector3.h"
#include "Interface/IAssetLibrary.h"
#include "Interface/IInputActions.h"
#include "Interface/IWindow.h"
#include "SceneGraph/Scene.h"

/// <summary>
/// タイトルの物を置き、開始の入力でゲームのシーンへ進ませる。
/// </summary>
class TitleScene {
public:
	/// <summary>
	/// GPUへの転送に間に合うようにアセットを読み、使うアクションを登録するので、起動のときに1回だけ呼ぶ。
	/// </summary>
	void Setup(KujataEngine::IAssetLibrary* assets, KujataEngine::IInputActions* inputActions, KujataEngine::IWindow* window);

	/// <summary>
	/// 空のSceneにタイトルの物を置く。
	/// </summary>
	void Build(KujataEngine::Scene* scene);

	// 自機のモデルを映すカメラの位置。
	KujataEngine::Vector3 cameraPosition = {0.0f, 1.0f, -4.0f};

private:
	KujataEngine::IWindow* window_ = nullptr;

	// Setupで読んでおく自機のモデル。
	KujataEngine::ModelHandles playerModel_;
};
