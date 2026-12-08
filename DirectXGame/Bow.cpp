#include "Bow.h"

#include <algorithm>
#include <utility>
#include <cmath>

void Bow::SetAttackPower(const AttackPower& power)
{
	// ImGui と設定ファイルのどちらからも、不正値や負の攻撃力を持ち込まない。
	const auto valid = [](float value) { return std::isfinite(value) ? std::clamp(value, 0.0f, 10000.0f) : 0.0f; };
	attackPower_ = {valid(power.first), valid(power.second), valid(power.finisher),
		valid(power.chargeMin), valid(power.chargeMax)};
	attackPower_.chargeMax = (std::max)(attackPower_.chargeMin, attackPower_.chargeMax);
}

void Bow::Reset()
{
	heldSeconds_ = 0.0f;
	cooldownRemaining_ = 0.0f;
	ResetCombo();
	heldComboStep_ = 1;
	isHolding_ = false;
	pendingShot_.reset();
	windupShot_.reset();
	windupRemaining_ = 0.0f;
}

float Bow::GetWindupRatio() const
{
	return IsWindingUp() ? 1.0f - windupRemaining_ / kFinisherWindup : 0.0f;
}

void Bow::ResetCombo()
{
	comboStep_ = 0;
	comboRemaining_ = 0.0f;
}

float Bow::GetChargeRatio() const
{
	// 短押しとチャージの境目を設け、通常射撃の性能を毎回一定にする。
	return std::clamp((heldSeconds_ - kChargeStartSeconds) /
		(GetFullChargeSeconds() - kChargeStartSeconds), 0.0f, 1.0f);
}

void Bow::Update(float deltaSeconds, bool pressed, bool held, bool canUse)
{
	const float seconds = (std::max)(0.0f, deltaSeconds);
	cooldownRemaining_ = (std::max)(0.0f, cooldownRemaining_ - seconds);
	comboRemaining_ = (std::max)(0.0f, comboRemaining_ - seconds);
	if (comboRemaining_ <= 0.0f) { ResetCombo(); }
	// 消費されなかった前フレームの通知を持ち越さない。
	pendingShot_.reset();
	if (!canUse)
	{
		ResetCombo();
		windupShot_.reset();
		windupRemaining_ = 0.0f;
		isHolding_ = false;
		heldSeconds_ = 0.0f;
		return;
	}
	if (windupShot_)
	{
		// これは入力予約ではなく、成立済みの3段目の予備動作。途中の新規押下は無視する。
		windupRemaining_ = (std::max)(0.0f, windupRemaining_ - seconds);
		if (windupRemaining_ <= 0.0f)
		{
			Fire(*windupShot_);
			windupShot_.reset();
		}
		return;
	}
	// 待ち時間中に押した入力は予約しない。再度押し直すまで発射しない。
	if (pressed && held && cooldownRemaining_ <= 0.0f)
	{
		isHolding_ = true;
		heldSeconds_ = 0.0f;
		heldComboStep_ = comboStep_ > 0 && comboStep_ < 3 ? comboStep_ + 1 : 1;
	}
	if (!isHolding_) { return; }
	if (held)
	{
		heldSeconds_ = (std::min)(heldSeconds_ + seconds, GetFullChargeSeconds());
		return; // 最大まで溜めても、離すまでは発射しない。
	}

	Shot shot;
	shot.chargeRatio = GetChargeRatio();
	shot.speed += (kChargedSpeed - shot.speed) * shot.chargeRatio;
	shot.range += (kChargedRange - shot.range) * shot.chargeRatio;
	shot.visualScale += (kChargedScale - shot.visualScale) * shot.chargeRatio;
	// チャージ射撃は通常コンボに数えない。全段とも基本の発射数は1本。
	if (shot.chargeRatio <= 0.0f)
	{
		shot.comboStep = heldComboStep_;
		if (heldComboStep_ == 3)
		{
			shot.finisher = true;
			shot.speed = 30.0f;
			shot.visualScale = 0.29f;
			shot.impactScale = 1.7f;
			windupShot_ = shot;
			windupRemaining_ = kFinisherWindup;
		}
	}
	isHolding_ = false;
	heldSeconds_ = 0.0f;
	if (!windupShot_) { Fire(shot); }
}

void Bow::Fire(const Shot& shot)
{
	if (shot.comboStep == 0) { ResetCombo(); }
	else
	{
		comboStep_ = shot.comboStep;
		comboRemaining_ = kComboWindow;
	}
	Shot emitted = shot;
	if (shot.comboStep == 0)
	{
		emitted.damage = attackPower_.chargeMin +
			(attackPower_.chargeMax - attackPower_.chargeMin) * shot.chargeRatio;
	}
	else
	{
		emitted.damage = shot.comboStep == 1 ? attackPower_.first
			: shot.comboStep == 2 ? attackPower_.second : attackPower_.finisher;
	}
	pendingShot_ = emitted;
	// 攻撃の基礎値を保ったまま、全コンボ段・チャージに同じラン強化を適用する。
	pendingShot_->damage *= modifiers_.damage;
	pendingShot_->arrowCount = 1 + std::clamp(modifiers_.extraArrows, 0, 8);
	pendingShot_->spreadRadians = (std::min)(0.8f, static_cast<float>(pendingShot_->arrowCount - 1) * 0.14f);
	pendingShot_->ricochets = modifiers_.ricochet ? 1 : 0;
	cooldownRemaining_ = (shot.finisher ? kFinisherRecovery : kShotInterval) * (shot.comboStep == 0 ? 1.0f : modifiers_.comboRecovery);
}

std::optional<Bow::Shot> Bow::ConsumeShot()
{
	return std::exchange(pendingShot_, std::nullopt);
}
