#pragma once

namespace KujataEngine {

// GameObject.hをincludeするとお互いを読み合ってしまうので、クラスの名前だけを伝える。
class GameObject;
class Scene;

/// <summary>
/// GameObjectに付ける機能のまとまりで、各コンポーネントはこれを継承する。
/// </summary>
class Component {
public:
	virtual ~Component() = default;

	/// <summary>
	/// 最初のUpdateの直前に1回だけ呼ばれる。
	/// </summary>
	virtual void Start() {}

	/// <summary>
	/// 毎フレーム1回呼ばれる。
	/// </summary>
	virtual void Update() {}

	/// <summary>
	/// 付いているGameObjectが消える直前に1回だけ呼ばれる。
	/// </summary>
	virtual void OnDestroy() {}

	/// <summary>
	/// Startが済んでいればtrueを返す。
	/// </summary>
	bool HasStarted() const { return hasStarted_; }

	/// <summary>
	/// まだStartを呼んでいなければ呼ぶ。
	/// </summary>
	void StartIfNeeded() {
		if (hasStarted_) {
			return;
		}
		hasStarted_ = true;
		Start();
	}

	void SetEnabled(bool isEnabled) { isEnabled_ = isEnabled; }
	bool IsEnabled() const { return isEnabled_; }

	/// <summary>
	/// 自分が付いているGameObjectを覚える。
	/// </summary>
	void SetOwner(GameObject* owner) {
		owner_ = owner;
	}

	/// <summary>
	/// 自分が付いているGameObjectを返す。
	/// </summary>
	GameObject* GetOwner() const {
		return owner_;
	}

	/// <summary>
	/// 自分がいるSceneを返し、GameObjectに付いた後から使える。
	/// </summary>
	Scene* GetScene() const;

	/// <summary>
	/// ITimeなどのサービスを型で受け取り、GameObjectに付いた後のStartから使える。
	/// </summary>
	template<typename T> T* GetService() const {
		// 登録する側がT*にしてから渡しているので、そのままT*に戻せる。
		return static_cast<T*>(FindService(T::kServiceName));
	}

private:
	/// <summary>
	/// 自分がいるSceneの登録簿から、名前でサービスを探す。
	/// </summary>
	void* FindService(const char* name) const;

	GameObject* owner_ = nullptr;
	bool isEnabled_ = true;
	bool hasStarted_ = false;
};

} // namespace KujataEngine
