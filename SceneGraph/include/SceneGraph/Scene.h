#pragma once

#include "Core/ServiceRegistry.h"
#include "SceneGraph/GameObject.h"

#include <functional>
#include <memory>
#include <vector>

namespace KujataEngine {

// ServiceRegistryに登録するときの名前。
const char* const kSceneServiceName = "Scene";

/// <summary>
/// GameObjectを集めて持ち、作った順に動かす入れ物。
/// </summary>
class Scene {
public:
	/// <summary>
	/// GameObjectを作って返し、消す責任はSceneが持つ。
	/// </summary>
	GameObject* CreateGameObject();

	/// <summary>
	/// 新しいComponentのStartを全部済ませてから作った順に更新し、途中で作った物は次のフレームから動く。
	/// </summary>
	void Update();

	/// <summary>
	/// 消える直前の物を受け取る処理を登録し、触れていた相手への後始末などに使う。
	/// </summary>
	void AddDestroyListener(std::function<void(GameObject*)> listener);

	/// <summary>
	/// 消す印の付いた物を、聞き手への通知とOnDestroyの後に消す。
	/// </summary>
	void FlushDestroyed();

	/// <summary>
	/// 全GameObjectのワールド行列を今の位置に合わせる。
	/// </summary>
	void UpdateWorldTransforms();

	/// <summary>
	/// 持っているGameObjectの一覧を返す。Sceneが消えるときは、OnDestroyを呼ばずにすべて消える。
	/// </summary>
	const std::vector<std::unique_ptr<GameObject>>& GetGameObjects() const { return gameObjects_; }

	/// <summary>
	/// Componentがサービスを受け取るための登録簿を覚える。
	/// </summary>
	void SetServices(ServiceRegistry* services) { services_ = services; }
	ServiceRegistry* GetServices() const { return services_; }

private:
	ServiceRegistry* services_ = nullptr;
	std::vector<std::unique_ptr<GameObject>> gameObjects_;
	std::vector<std::function<void(GameObject*)>> destroyListeners_;
};

} // namespace KujataEngine
