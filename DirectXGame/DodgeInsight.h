#pragma once
#include <algorithm>

// 回避開始直後に実際の攻撃をすり抜けたときだけ、敵側の時間を遅くする。
// 持続と再使用は実時間、受付窓はプレイヤーの行動時間で進める。報酬中は更新しない。
class DodgeInsight {
public:
	static constexpr float kWindow = 0.12f, kDuration = 0.8f, kCooldown = 3.0f, kEnemyScale = 0.3f;
	void Reset() { *this = DodgeInsight{}; }
	void SetEnabled(bool enabled) { enabled_ = enabled; }
	void BeginDodge() { window_ = enabled_ ? kWindow : 0.0f; }
	void Update(float playerSeconds, float realSeconds)
	{
		window_ = (std::max)(0.0f, window_ - (std::max)(0.0f, playerSeconds));
		remaining_ = (std::max)(0.0f, remaining_ - (std::max)(0.0f, realSeconds));
		cooldown_ = (std::max)(0.0f, cooldown_ - (std::max)(0.0f, realSeconds));
	}
	bool AvoidAttack()
	{
		if (!enabled_ || window_ <= 0 || cooldown_ > 0) { return false; }
		remaining_ = kDuration; cooldown_ = kCooldown; window_ = 0;
		return true;
	}
	bool IsActive() const { return enabled_ && remaining_ > 0; }
	float Remaining() const { return remaining_; }
	float Cooldown() const { return cooldown_; }
	float EnemyScale(float worldScale) const { return IsActive() ? (std::min)(worldScale, kEnemyScale) : worldScale; }
private:
	bool enabled_ = false;
	float window_ = 0, remaining_ = 0, cooldown_ = 0;
};
