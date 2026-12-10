#include "SceneGraph/Component.h"

#include "Core/Assert.h"
#include "SceneGraph/GameObject.h"
#include "SceneGraph/Scene.h"

namespace KujataEngine {

Scene* Component::GetScene() const {
	// コンストラクタではまだ付いていないので、Start以降で呼ぶ。
	KUJATA_ASSERT(owner_ != nullptr);
	return owner_->GetScene();
}

void* Component::FindService(const char* name) const {
	ServiceRegistry* services = GetScene()->GetServices();
	KUJATA_ASSERT(services != nullptr);

	// 見つからないのは、そのモジュールをModuleHubに入れ忘れたとき。
	void* service = services->Get(name);
	KUJATA_ASSERT(service != nullptr);
	return service;
}

} // namespace KujataEngine
