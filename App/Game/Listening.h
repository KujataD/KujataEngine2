#pragma once
#include <SceneGraph/Component.h>
#include <Interface/IInputActions.h>
#include "PlayerController.h"

class Listening : public KujataEngine::Component {
public:
	explicit Listening(PlayerController* controller);

	static void RegisterActions(KujataEngine::IInputActions* inputActions);

	void Start() override;
	void Update() override;

	/// <summary>
	/// 聞いている間で、positionが自機から水平にhearingRadius以内ならtrueを返す。
	/// </summary>
	bool IsHeard(const KujataEngine::Vector3& position) const;

	// 聞こえる水平の距離。
	float hearingRadius = 10.0f;

private:
	static constexpr const char* kListenAction = "Listen";

	// ……入力の窓口、PlayerController、聞いているかのフラグ
};