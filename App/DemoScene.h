#pragma once

#include "Core/Math/Vector3.h"
#include "Interface/IAssetLibrary.h"
#include "Interface/IConsoleCommands.h"
#include "Interface/IInputActions.h"
#include "Interface/ILineRenderer.h"
#include "Interface/IParticleRenderer.h"
#include "Interface/ITime.h"
#include "SceneGraph/Scene.h"

#include <cstdint>

namespace KujataEngine {
class Camera;
}

/// <summary>
/// 動作確認用に、平らな床と光と、歩いて見回せるカメラと、線の描画を確かめる箱と、崩れては集まる粒子を置き、使うアクションとdebugcameraのコマンドを登録する。
/// </summary>
class DemoScene {
public:
	DemoScene(KujataEngine::Scene* scene, KujataEngine::IAssetLibrary* assets, KujataEngine::IInputActions* inputActions, KujataEngine::ITime* time, KujataEngine::IConsoleCommands* consoleCommands, KujataEngine::ILineRenderer* lineRenderer, KujataEngine::IParticleRenderer* particleRenderer);

	/// <summary>
	/// シーンの物を置き、アクションとコマンドを登録する。
	/// </summary>
	void Build();

	// 目の高さ。
	float eyeHeight = 1.6f;

	// 床の一辺の長さと厚みで、上の面が高さ0になるように置く。
	float floorSize = 40.0f;
	float floorThickness = 0.2f;

	// 線の描画を確かめる箱の位置で、目の正面の少し先に置く。
	KujataEngine::Vector3 lineCheckBoxPosition = {0.0f, 0.5f, 6.0f};

	// 粒子の描画を確かめる球と円環の位置で、線の箱の両脇の奥に置く。
	KujataEngine::Vector3 particleSpherePosition = {-4.0f, 1.2f, 8.0f};
	KujataEngine::Vector3 particleTorusPosition = {4.0f, 1.2f, 8.0f};

	// 粒子1つの粒の数で、重なって明るくなりすぎないように明るさと組で決める。
	uint32_t particlePointCount = 20000;
	float particleIntensity = 0.15f;

private:
	/// <summary>
	/// 光がないというログを出さないための光を置く。
	/// </summary>
	void CreateLight();

	/// <summary>
	/// 平らなアリーナの床として、薄く広い立方体を置く。
	/// </summary>
	void CreateFloor();

	/// <summary>
	/// 線の描画を確かめるために、一辺1の箱を置き、線の箱と格子などを毎フレーム重ねる。
	/// </summary>
	void CreateLineCheckBox();

	/// <summary>
	/// 指定の形の粒子を置き、決めた間隔で崩しては集める。
	/// </summary>
	void CreateBreathingParticles(KujataEngine::ParticleShapeHandle shape, const KujataEngine::Vector3& position);

	/// <summary>
	/// 粒子の描画を確かめる、球と円環の粒子を置く。
	/// </summary>
	void CreateParticleCheck();

	/// <summary>
	/// 目になるカメラを置いて返す。
	/// </summary>
	KujataEngine::Camera* CreateEye();

	/// <summary>
	/// ターミナルのdebugcameraで切り替わるデバッグカメラを置く。
	/// </summary>
	void CreateDebugCamera(KujataEngine::Camera* mainCamera);

	KujataEngine::Scene* scene_;
	KujataEngine::IAssetLibrary* assets_;
	KujataEngine::IInputActions* inputActions_;
	KujataEngine::ITime* time_;
	KujataEngine::IConsoleCommands* consoleCommands_;
	KujataEngine::ILineRenderer* lineRenderer_;
	KujataEngine::IParticleRenderer* particleRenderer_;
};
