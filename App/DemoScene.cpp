#include "DemoScene.h"

#include "Interface/LineShapes.h"
#include "ParticleRendering/ParticleRenderer.h"
#include "ParticleRendering/ParticleShapes.h"
#include "Renderer/Camera.h"
#include "Renderer/DebugCamera.h"
#include "Renderer/DirectionalLight.h"
#include "Renderer/MeshRenderer.h"

#include <algorithm>
#include <cmath>

using namespace KujataEngine;

/// <summary>
/// 決めた間隔で、付いている物の粒子を崩したり集めたりして、粒を動かす工程を確かめる。
/// </summary>
class ParticleBreather : public Component {
public:
	ParticleBreather(ITime* time, ParticleRenderer* particles) {
		time_ = time;
		particles_ = particles;
	}

	void Update() override {
		elapsedSeconds_ += time_->GetDeltaTime();
		if (elapsedSeconds_ < toggleSeconds) {
			return;
		}
		elapsedSeconds_ = 0.0f;

		isCrumbled_ = !isCrumbled_;
		if (isCrumbled_) {
			particles_->Crumble();
		} else {
			particles_->GatherAll();
		}
	}

	// 崩れる状態と集まる状態を切り替える間隔で、単位は秒。
	float toggleSeconds = 2.5f;

private:
	ITime* time_ = nullptr;
	ParticleRenderer* particles_ = nullptr;
	float elapsedSeconds_ = 0.0f;
	bool isCrumbled_ = false;
};

/// <summary>
/// 付いている物の箱に重ねて線の箱を描き、床の格子と球と太い線も描いて、線の描画を確かめる。
/// </summary>
class LineShowcase : public Component {
public:
	/// <summary>
	/// floorSizeは格子を描く床の一辺の長さ。
	/// </summary>
	LineShowcase(ILineRenderer* lineRenderer, float floorSize) {
		lineRenderer_ = lineRenderer;
		floorSize_ = floorSize;
	}

	void Update() override {
#ifdef USE_IMGUI
		const Vector4 magenta = {1.0f, 0.2f, 0.9f, 1.0f};
		const Vector4 faintGray = {0.6f, 0.6f, 0.6f, 0.35f};
		const Vector4 cyan = {0.2f, 0.9f, 1.0f, 1.0f};
		const Vector4 red = {1.0f, 0.25f, 0.2f, 1.0f};
		const Vector4 green = {0.3f, 1.0f, 0.4f, 1.0f};
		const Vector4 yellow = {1.0f, 0.9f, 0.2f, 1.0f};

		// MeshRendererの立方体と同じ行列を渡すので、メッシュの辺にぴったり重なる。
		SubmitLineBox(*lineRenderer_, GetOwner()->GetTransform().matWorld_, magenta);

		// 床に1マス1の格子を、床の面より少しだけ上に描く。
		const Matrix4x4 gridWorld = MakeAffineMatrix({floorSize_, 1.0f, floorSize_}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.01f, 0.0f});
		SubmitLineGrid(*lineRenderer_, gridWorld, faintGray, static_cast<int>(floorSize_), static_cast<int>(floorSize_));

		const Matrix4x4 sphereWorld = MakeAffineMatrix({1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {2.0f, 1.0f, 6.0f});
		SubmitLineSphere(*lineRenderer_, sphereWorld, cyan);

		// ワールドの長さで太い線と、ピクセルで太い線。
		lineRenderer_->SubmitThickLine({-2.5f, 0.0f, 6.0f}, {-2.5f, 2.0f, 6.0f}, red, 0.1f, LineWidthUnit::World);
		lineRenderer_->SubmitThickLine({-2.0f, 0.2f, 8.0f}, {3.0f, 0.2f, 8.0f}, green, 4.0f, LineWidthUnit::Pixel);

		// 箱の中を通る線を、深度テストなしで描き、箱に隠れずに見えることを確かめる。
		lineRenderer_->SubmitLine({-1.0f, 0.5f, 6.0f}, {1.0f, 0.5f, 6.0f}, yellow, false);
#endif // USE_IMGUI
	}

private:
	ILineRenderer* lineRenderer_;
	float floorSize_;
};

/// <summary>
/// 目になるカメラを、歩かせて見回させる。
/// </summary>
class EyeController : public Component {
public:
	EyeController(IInputActions* inputActions, ITime* time, Camera* camera) {
		inputActions_ = inputActions;
		time_ = time;
		camera_ = camera;
	}

	/// <summary>
	/// 歩く、見回すアクションを登録する。
	/// </summary>
	static void RegisterActions(IInputActions* inputActions) {
		inputActions->AddAxis2D(kMoveAction);
		inputActions->BindKeys2D(kMoveAction, Key::W, Key::S, Key::A, Key::D);
		inputActions->BindKeys2D(kMoveAction, Key::Up, Key::Down, Key::Left, Key::Right);
		inputActions->BindPadStick(kMoveAction, PadStick::Left);

		inputActions->AddAxis2D(kLookAction);
		inputActions->BindMouseMove(kLookAction);

		inputActions->AddButton(kLookEnabledAction);
		inputActions->BindMouseButton(kLookEnabledAction, MouseButton::Right);
	}

	void Update() override {
		// デバッグカメラの接続中はカメラが無効になるので、その間は同じキーで目が動かないようにする。
		if (!camera_->IsEnabled()) {
			return;
		}

		WorldTransform& transform = GetOwner()->GetTransform();

		// マウスの右を押している間だけ、マウスの動きで見回す。
		if (inputActions_->IsHeld(kLookEnabledAction)) {
			const Vector2 look = inputActions_->GetAxis2D(kLookAction);
			transform.rotation_.y += look.x * lookRadiansPerPixel;
			transform.rotation_.x = std::clamp(transform.rotation_.x + look.y * lookRadiansPerPixel, -kMaxPitch, kMaxPitch);
		}

		// 上や下を向いていても同じ高さを歩くように、Y軸まわりの向きだけで前と右を決める。
		const Vector3 forward = {std::sin(transform.rotation_.y), 0.0f, std::cos(transform.rotation_.y)};
		const Vector3 right = {forward.z, 0.0f, -forward.x};
		const Vector2 move = inputActions_->GetAxis2D(kMoveAction);
		const float distance = walkSpeed * time_->GetDeltaTime();
		transform.translation_ += forward * (move.y * distance);
		transform.translation_ += right * (move.x * distance);
	}

	// 1秒に歩く距離。
	float walkSpeed = 4.0f;

	// マウスを1ピクセル動かしたときに回る角度で、単位はラジアン。
	float lookRadiansPerPixel = 0.003f;

private:
	// アクションの名前。
	static constexpr const char* kMoveAction = "Move";
	static constexpr const char* kLookAction = "Look";
	static constexpr const char* kLookEnabledAction = "LookEnabled";

	// 真上と真下を越えて裏返らないようにする、上下の向きの限界で、単位はラジアン。
	static constexpr float kMaxPitch = 1.4f;

	IInputActions* inputActions_;
	ITime* time_;
	Camera* camera_;
};

DemoScene::DemoScene(Scene* scene, IAssetLibrary* assets, IInputActions* inputActions, ITime* time, IConsoleCommands* consoleCommands, ILineRenderer* lineRenderer, IParticleRenderer* particleRenderer) {
	scene_ = scene;
	assets_ = assets;
	inputActions_ = inputActions;
	time_ = time;
	consoleCommands_ = consoleCommands;
	lineRenderer_ = lineRenderer;
	particleRenderer_ = particleRenderer;
}

void DemoScene::Build() {
	EyeController::RegisterActions(inputActions_);
	CreateLight();
	CreateFloor();
	CreateLineCheckBox();
	CreateParticleCheck();

	Camera* camera = CreateEye();
	CreateDebugCamera(camera);
}

void DemoScene::CreateLight() {
	GameObject* light = scene_->CreateGameObject();
	light->GetTransform().rotation_ = {0.9f, -0.5f, 0.0f};
	light->AddComponent<DirectionalLight>();
}

void DemoScene::CreateFloor() {
	GameObject* floor = scene_->CreateGameObject();
	floor->GetTransform().translation_ = {0.0f, -floorThickness * 0.5f, 0.0f};
	floor->GetTransform().scale_ = {floorSize, floorThickness, floorSize};
	floor->AddComponent<MeshRenderer>(assets_->GetCubeMesh(), assets_->GetWhiteTexture());
}

void DemoScene::CreateLineCheckBox() {
	GameObject* box = scene_->CreateGameObject();
	box->GetTransform().translation_ = lineCheckBoxPosition;
	box->AddComponent<MeshRenderer>(assets_->GetCubeMesh(), assets_->GetWhiteTexture());
	box->AddComponent<LineShowcase>(lineRenderer_, floorSize);
}

void DemoScene::CreateBreathingParticles(ParticleShapeHandle shape, const Vector3& position) {
	GameObject* object = scene_->CreateGameObject();
	object->GetTransform().translation_ = position;
	ParticleRenderer* particles = object->AddComponent<ParticleRenderer>(particleRenderer_, shape);
	particles->intensity = particleIntensity;
	object->AddComponent<ParticleBreather>(time_, particles);
}

void DemoScene::CreateParticleCheck() {
	const ParticleShapeHandle sphere = particleRenderer_->AddShape(CreateSphereParticleShape(particlePointCount, 1.0f, {0.3f, 0.7f, 1.0f}));
	const ParticleShapeHandle torus = particleRenderer_->AddShape(CreateTorusParticleShape(particlePointCount, 0.9f, 0.3f, {1.0f, 0.6f, 0.2f}));
	CreateBreathingParticles(sphere, particleSpherePosition);
	CreateBreathingParticles(torus, particleTorusPosition);
}

Camera* DemoScene::CreateEye() {
	GameObject* eye = scene_->CreateGameObject();
	eye->GetTransform().translation_ = {0.0f, eyeHeight, 0.0f};
	Camera* camera = eye->AddComponent<Camera>();
	eye->AddComponent<EyeController>(inputActions_, time_, camera);
	return camera;
}

void DemoScene::CreateDebugCamera(Camera* mainCamera) {
	DebugCamera* debugCamera = scene_->CreateGameObject()->AddComponent<DebugCamera>(inputActions_, time_, mainCamera);

	consoleCommands_->AddCommand("debugcamera", [debugCamera]() {
		debugCamera->Toggle();
	});
}
