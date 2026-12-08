#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

// ボスの攻撃順と時間管理。描画や座標を持たず、実時間・スローとも同じ規則で進む。
class BossBehavior {
public:
	enum class State { Chase, Windup, Active, Recovery };
	void Reset() { *this = BossBehavior{}; }
	void Update(float seconds, float distance, bool enraged)
	{
		activeThisFrame_ = false;
		rushMoveSeconds_ = 0.0f;
		if (!std::isfinite(seconds) || seconds <= 0.0f) { return; }
		if (state_ == State::Chase)
		{
			elapsed_ += seconds;
			if (distance <= 2.8f || elapsed_ >= 1.4f)
			{
				state_ = State::Windup;
				elapsed_ = 0.0f;
				rush_ = (serial_ % 2) == 1;
				++serial_;
				windup_ = rush_ ? (enraged ? 0.6f : 0.8f) : (enraged ? 0.65f : 0.9f);
				recovery_ = enraged ? 0.65f : 1.0f;
			}
			return;
		}
		// 長いフレームで短い攻撃判定期間を飛び越えても、判定と移動時間を残す。
		float remaining = seconds;
		for (int transition = 0; transition < 3 && remaining > 0.0f && state_ != State::Chase; ++transition)
		{
			const float duration = state_ == State::Windup ? windup_ : state_ == State::Active ? (rush_ ? 0.55f : 0.18f) : recovery_;
			const float step = (std::min)(remaining, (std::max)(0.0f, duration - elapsed_));
			if (state_ == State::Active)
			{
				activeThisFrame_ = true;
				if (rush_) { rushMoveSeconds_ += step; }
			}
			elapsed_ += step;
			remaining -= step;
			if (elapsed_ + 0.00001f < duration) { break; }
			state_ = state_ == State::Windup ? State::Active : state_ == State::Active ? State::Recovery : State::Chase;
			elapsed_ = 0.0f;
			if (state_ == State::Active) { activeThisFrame_ = true; }
		}
	}
	State GetState() const { return state_; }
	bool IsRush() const { return rush_; }
	bool IsActiveThisFrame() const { return activeThisFrame_; }
	float GetRushMoveSeconds() const { return rushMoveSeconds_; }
	float GetWindupRatio() const { return windup_ > 0.0f ? std::clamp(elapsed_ / windup_, 0.0f, 1.0f) : 0.0f; }
	uint64_t GetAttackSerial() const { return serial_; }
private:
	State state_ = State::Chase;
	float elapsed_ = 0.0f;
	float windup_ = 0.9f;
	float recovery_ = 1.0f;
	float rushMoveSeconds_ = 0.0f;
	bool rush_ = false;
	bool activeThisFrame_ = false;
	uint64_t serial_ = 0;
};
