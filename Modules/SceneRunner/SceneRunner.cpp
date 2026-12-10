#include "SceneRunner.h"

#include <cstdio>

namespace KujataEngine {

std::vector<std::string> SceneRunner::GetProvidedServices() {
	return { kSceneServiceName, kSceneSwitcherServiceName };
}

void SceneRunner::Startup(ServiceRegistry& services, FrameLoop& frameLoop) {
	services.Register(kSceneServiceName, &scene_);
	services.Register(kSceneSwitcherServiceName, static_cast<ISceneSwitcher*>(this));

	// Componentが自分でサービスを受け取れるように、登録簿を渡す。
	scene_.SetServices(&services);

	// Updateの途中で物が入れ替わらないように、切り替えは更新の前に済ませる。
	frameLoop.Register(kUpdate, [this]() {
		ApplySceneChange();
		scene_.Update();
	});

	// 物理が終わった後に消す物を消し、描画の前に行列を今の位置に合わせる。
	frameLoop.Register(kLateUpdate, [this]() {
		scene_.FlushDestroyed();
		scene_.UpdateWorldTransforms();
	});
}

void SceneRunner::AddScene(const std::string& name, std::function<void(Scene*)> build) {
	sceneBuilders_[name] = build;
}

void SceneRunner::ChangeScene(const std::string& name) {
	if (sceneBuilders_.count(name) == 0) {
		printf("登録されていないシーンなので、切り替えずに続けます: %s\n", name.c_str());
		return;
	}

	// 同じフレームに何度も呼ばれたら、最後の指定を使う。
	nextSceneName_ = name;
	hasNextScene_ = true;
}

Scene* SceneRunner::GetScene() {
	return &scene_;
}

void SceneRunner::ApplySceneChange() {
	if (!hasNextScene_) {
		return;
	}
	hasNextScene_ = false;

	// 物理などの後始末とOnDestroyが走るように、印を付けてから消す。
	for (const std::unique_ptr<GameObject>& gameObject : scene_.GetGameObjects()) {
		gameObject->Destroy();
	}
	scene_.FlushDestroyed();

	sceneBuilders_[nextSceneName_](&scene_);
}

} // namespace KujataEngine
