#pragma once

#include <functional>
#include <string>

namespace KujataEngine {

class Scene;

// ServiceRegistryに登録するときの名前。
const char* const kSceneSwitcherServiceName = "SceneSwitcher";

/// <summary>
/// タイトルやゲームなどのシーンを名前で登録し、切り替えるための窓口。
/// </summary>
class ISceneSwitcher {
public:
	// Component::GetServiceが型から引く名前。
	static inline const char* const kServiceName = kSceneSwitcherServiceName;

	virtual ~ISceneSwitcher() = default;

	/// <summary>
	/// シーンを名前で登録し、buildは空になったSceneに物を置く処理。
	/// </summary>
	virtual void AddScene(const std::string& name, std::function<void(Scene*)> build) = 0;

	/// <summary>
	/// 次のフレームの最初に今の物を全部消してnameのシーンを組み、同じ名前なら組み直す。
	/// </summary>
	virtual void ChangeScene(const std::string& name) = 0;
};

} // namespace KujataEngine
