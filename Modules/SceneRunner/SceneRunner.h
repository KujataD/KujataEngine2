#pragma once

#include "Core/IModule.h"
#include "Interface/ISceneSwitcher.h"
#include "SceneGraph/Scene.h"

#include <string>
#include <unordered_map>

namespace KujataEngine {

/// <summary>
/// Sceneを毎フレーム更新し、登録されたシーンへの切り替えも行うモジュールで、描画がなくても動く。
/// </summary>
class SceneRunner : public IModule, public ISceneSwitcher {
public:
	std::vector<std::string> GetProvidedServices() override;
	void Startup(ServiceRegistry& services, FrameLoop& frameLoop) override;

	void AddScene(const std::string& name, std::function<void(Scene*)> build) override;
	void ChangeScene(const std::string& name) override;

	Scene* GetScene();

private:
	/// <summary>
	/// 切り替えの予約があれば、今の物を全部消して次のシーンを組む。
	/// </summary>
	void ApplySceneChange();

	Scene scene_;

	// シーンの名前から、物を置く処理を引く。
	std::unordered_map<std::string, std::function<void(Scene*)>> sceneBuilders_;

	// 予約された次のシーンの名前で、予約がなければ空。
	std::string nextSceneName_;
	bool hasNextScene_ = false;
};

} // namespace KujataEngine
