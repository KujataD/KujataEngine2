#include "SceneGraph/Scene.h"

#include <algorithm>

namespace KujataEngine {

GameObject* Scene::CreateGameObject() {
	gameObjects_.push_back(std::make_unique<GameObject>());
	GameObject* gameObject = gameObjects_.back().get();
	gameObject->SetScene(this);
	return gameObject;
}

void Scene::Update() {
	// 途中で作った物で一覧が伸びても壊れないように、始めた時点の数だけを番号で回す。
	const size_t objectCount = gameObjects_.size();

	// どの物のUpdateよりも前に、新しいComponentのStartを全部済ませる。
	for (size_t i = 0; i < objectCount; i++) {
		GameObject* gameObject = gameObjects_[i].get();
		if (gameObject->IsActive() && !gameObject->IsDestroyed()) {
			gameObject->StartComponents();
		}
	}

	for (size_t i = 0; i < objectCount; i++) {
		GameObject* gameObject = gameObjects_[i].get();
		if (gameObject->IsActive() && !gameObject->IsDestroyed()) {
			gameObject->Update();
		}
	}
}

void Scene::AddDestroyListener(std::function<void(GameObject*)> listener) {
	destroyListeners_.push_back(listener);
}

void Scene::FlushDestroyed() {
	// 先に集めておくので、この処理の中で新しく印を付けた物は次のフレームで消える。
	std::vector<GameObject*> destroyedObjects;
	for (const std::unique_ptr<GameObject>& gameObject : gameObjects_) {
		if (gameObject->IsDestroyed()) {
			destroyedObjects.push_back(gameObject.get());
		}
	}

	// 触れていた相手への通知とOnDestroyは、消す物がまだ全部残っているうちに行う。
	for (GameObject* gameObject : destroyedObjects) {
		for (const std::function<void(GameObject*)>& listener : destroyListeners_) {
			listener(gameObject);
		}
		gameObject->CallOnDestroy();
	}

	// 一覧から外すと、持っていたunique_ptrと一緒に物も消える。
	for (GameObject* gameObject : destroyedObjects) {
		gameObjects_.erase(std::find_if(gameObjects_.begin(), gameObjects_.end(), [gameObject](const std::unique_ptr<GameObject>& owned) { return owned.get() == gameObject; }));
	}
}

void Scene::UpdateWorldTransforms() {
	for (const std::unique_ptr<GameObject>& gameObject : gameObjects_) {
		gameObject->GetTransform().UpdateWorldMatrix();
	}
}

} // namespace KujataEngine
