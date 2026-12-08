#pragma once
#include <SceneGraph/Component.h>

class Health : public KujataEngine::Component {
public:
	explicit Health(int hp);

	void Damage(int damage) {
		if (isInvincible) {
			return;
		}
		hp_ -= damage > 0 ? damage : 0;

		if (hp_ < 0) {
			hp_ = 0;
		}
	}

	bool IsAlive() const { return hp_ > 0; }
	int GetHP() const { return hp_; }

	/// <summary>
	/// 作ったときのHPを、最大のHPとして返す。
	/// </summary>
	int GetMaxHP() const { return maxHp_; }

	/// <summary>
	/// HPを最大まで戻す。
	/// </summary>
	void Revive() { hp_ = maxHp_; }

	// trueの間はHPが減らず、作っている間の確かめに使う。
	bool isInvincible = false;

private:
	int hp_;
	int maxHp_;
};
