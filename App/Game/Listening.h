#pragma once

#include "KujataEngine.h"
#include "PlayerController.h"

/// <summary>
/// ボタンを押している間、自機の近くにいる敵の位置を壁越しに知る。
/// </summary>
class Listening : public KujataEngine::Component {
public:
	explicit Listening(PlayerController* controller);

	/// <summary>
	/// 聞くのに使うアクションを登録する。
	/// </summary>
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

	KujataEngine::IInputActions* inputActions_ = nullptr;
	PlayerController* controller_;

	// このフレームで聞いているかどうか。
	bool isListening_ = false;
};