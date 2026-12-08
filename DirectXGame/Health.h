#pragma once

#include <algorithm>
#include <cmath>

// 敵・ボスなどで共有できるHP計算。描画や死亡演出は呼び出し側が担当する。
class Health {
public:
	void Reset(float maximum = 50.0f)
	{
		maximum_ = std::isfinite(maximum) ? std::clamp(maximum, 1.0f, 10000.0f) : 50.0f;
		current_ = maximum_;
	}
	// 実際に減ったHPを返す。死亡済み・0以下・不正なダメージでは変化しない。
	float ApplyDamage(float damage)
	{
		if (!std::isfinite(damage) || damage <= 0.0f) { return 0.0f; }
		const float applied = (std::min)(current_, damage);
		current_ -= applied;
		return applied;
	}
	float Current() const { return current_; }
	// フェーズ報酬による回復。上限を越えず、不正値を持ち込まない。
	void Heal(float amount)
	{
		if (std::isfinite(amount) && amount > 0.0f) { current_ = (std::min)(maximum_, current_ + amount); }
	}
	float Maximum() const { return maximum_; }
	bool IsEmpty() const { return current_ <= 0.0f; }

private:
	float maximum_ = 50.0f;
	float current_ = 50.0f;
};
