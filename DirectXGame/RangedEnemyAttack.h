#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// 射撃の固定手順。予告開始時に狙いを決め、0.7秒後に1発だけ撃つ。
class RangedEnemyAttack {
public:
	enum class State { Move, Aim, Recovery };
	static constexpr float kAim = 0.7f;
	static constexpr float kRecovery = 1.3f;
	static constexpr float kAimDistance = 9.0f;
	static constexpr float kStopDistance = 7.0f;
	void Reset(float delay = 0.0f) { *this = RangedEnemyAttack{}; initialDelay_ = (std::max)(0.0f, delay); }
	void Update(float seconds, bool canAim)
	{
		justFired_ = false;
		if (!std::isfinite(seconds) || seconds <= 0.0f) { return; }
		if (state_ == State::Move)
		{
			initialDelay_ = (std::max)(0.0f, initialDelay_ - seconds);
			if (canAim && initialDelay_ <= 0.0f) { state_ = State::Aim; elapsed_ = 0.0f; ++serial_; }
			return;
		}
		elapsed_ += seconds;
		if (state_ == State::Aim && elapsed_ + 0.00001f >= kAim)
		{
			elapsed_ = (std::max)(0.0f, elapsed_ - kAim);
			state_ = State::Recovery;
			justFired_ = true;
		}
		if (state_ == State::Recovery && elapsed_ >= kRecovery) { state_ = State::Move; elapsed_ = 0.0f; }
	}
	State GetState() const { return state_; }
	bool JustFired() const { return justFired_; }
	uint64_t GetSerial() const { return serial_; }
	float GetAimRatio() const { return std::clamp(elapsed_ / kAim, 0.0f, 1.0f); }
private:
	State state_ = State::Move;
	float elapsed_ = 0.0f;
	float initialDelay_ = 0.0f;
	bool justFired_ = false;
	uint64_t serial_ = 0;
};
