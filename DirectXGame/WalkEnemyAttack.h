#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

// 近接攻撃の時間管理。行動選択や描画とは分け、予告→判定→硬直を順番に実行する。
class WalkEnemyAttack {
public:
	enum class State { Chase, Windup, Active, Recovery };
	static constexpr float kWindup = 0.5f;
	static constexpr float kActive = 0.12f;
	static constexpr float kRecovery = 0.75f;
	static constexpr float kRange = 1.4f;
	static constexpr float kHalfAngle = 0.9599311f; // 前方110度（半角55度、ラジアン）。
	static constexpr float kDamage = 8.0f;
	void Reset(float reactionDelay = 0.0f)
	{
		*this = WalkEnemyAttack{};
		reactionDelay_ = (std::max)(0.0f, reactionDelay);
		remainingReaction_ = reactionDelay_;
	}
	void Update(float seconds, bool canStart)
	{
		activeThisFrame_ = false;
		if (!std::isfinite(seconds) || seconds <= 0.0f) { return; }
		if (state_ == State::Chase)
		{
			if (!canStart) { return; }
			// 範囲に入ってから少し待つ。敵ごとに待ちをずらし、一斉攻撃を起こりにくくする。
			remainingReaction_ = (std::max)(0.0f, remainingReaction_ - seconds);
			if (remainingReaction_ > 0.0f) { return; }
			state_ = State::Windup;
			elapsed_ = 0.0f;
			++serial_;
			return;
		}
		float remaining = seconds;
		for (int transition = 0; transition < 3 && remaining > 0.0f && state_ != State::Chase; ++transition)
		{
			const float duration = state_ == State::Windup ? kWindup : state_ == State::Active ? kActive : kRecovery;
			const float step = (std::min)(remaining, (std::max)(0.0f, duration - elapsed_));
			if (state_ == State::Active) { activeThisFrame_ = true; }
			elapsed_ += step;
			remaining -= step;
			if (elapsed_ + 0.00001f < duration) { break; }
			state_ = state_ == State::Windup ? State::Active : state_ == State::Active ? State::Recovery : State::Chase;
			elapsed_ = 0.0f;
			if (state_ == State::Active) { activeThisFrame_ = true; }
			if (state_ == State::Chase) { remainingReaction_ = reactionDelay_; }
		}
	}
	State GetState() const { return state_; }
	bool IsActiveThisFrame() const { return activeThisFrame_; }
	uint64_t GetSerial() const { return serial_; }
	float GetWindupRatio() const { return std::clamp(elapsed_ / kWindup, 0.0f, 1.0f); }
	float GetRecoveryRatio() const { return std::clamp(elapsed_ / kRecovery, 0.0f, 1.0f); }
private:
	State state_ = State::Chase;
	float elapsed_ = 0.0f;
	float reactionDelay_ = 0.0f;
	float remainingReaction_ = 0.0f;
	uint64_t serial_ = 0;
	bool activeThisFrame_ = false;
};
