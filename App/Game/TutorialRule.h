#pragma once

#include "KujataEngine.h"

#include <string>
#include <vector>

class PlayerController;
class Target;
class Weapon;

/// <summary>
/// 射撃訓練場で、操作を1つずつ案内する。今の手順ができたら少し褒めてから次へ進め、全部終えたら決定でタイトルへ戻す。
/// </summary>
class TutorialRule : public KujataEngine::Component {
public:
	TutorialRule(PlayerController* controller, Weapon* weapon, const std::vector<Target*>& targets, KujataEngine::TextRenderer* text);

	/// <summary>
	/// 終えた後にタイトルへ戻るのに使うアクションを登録する。
	/// </summary>
	static void RegisterActions(KujataEngine::IInputActions* inputActions);

	void Start() override;
	void Update() override;

private:
	/// <summary>
	/// 手順の順番。
	/// </summary>
	enum Step {
		kMove,
		kShoot,
		kReload,
		kAimShoot,
		kSprint,
		kFinish,
		kStepCount,
	};

	static constexpr const char* kConfirmAction = "TutorialConfirm";

	// 動いたと見なす、手順を始めた位置からの水平の距離。
	static constexpr float kMoveDistance = 2.0f;

	// 撃って倒す的の数と、構えて倒す的の数。
	static constexpr int kShootCount = 3;
	static constexpr int kAimShootCount = 1;

	// 走ったと見なす、走り続けた秒数。
	static constexpr float kSprintSeconds = 1.0f;

	// できたと出してから次の手順へ進むまでの秒数。
	static constexpr float kClearedSeconds = 1.0f;

	/// <summary>
	/// 今の手順の条件を満たしたらtrueを返す。
	/// </summary>
	bool IsStepCleared() const;

	/// <summary>
	/// 今の手順の案内と、進み具合を文に書く。
	/// </summary>
	void ShowStep();

	/// <summary>
	/// 次の手順へ進め、手順ごとの数え方を最初に戻す。
	/// </summary>
	void BeginStep(int stepIndex);

	/// <summary>
	/// このフレームで倒れた的を数える。
	/// </summary>
	void CountKnockdowns();

	KujataEngine::ITime* time_ = nullptr;
	KujataEngine::IInputActions* inputActions_ = nullptr;
	KujataEngine::ISceneSwitcher* sceneSwitcher_ = nullptr;

	PlayerController* controller_;
	Weapon* weapon_;
	std::vector<Target*> targets_;
	KujataEngine::TextRenderer* text_;

	int stepIndex_ = kMove;

	// 前のフレームで、的ごとに倒れていたか。
	std::vector<bool> wasDown_;

	// 今の手順で倒した的の数。
	int knockdownCount_ = 0;

	// 今の手順を始めたときの自機の位置。
	KujataEngine::Vector3 stepStartPosition_ = {};

	// 今の手順でリロードを始めたかと、前のフレームでリロード中だったか。
	bool hasStartedReload_ = false;
	bool wasReloading_ = false;

	// 今の手順で走り続けた秒数。
	float sprintSeconds_ = 0.0f;

	// できたと出している残りの秒数で、0より大きい間は次へ進むのを待つ。
	float clearedRemainingSeconds_ = 0.0f;
};
