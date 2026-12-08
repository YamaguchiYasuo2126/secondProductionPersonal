#include "Axe.h"

#include <algorithm>
#include <cmath>
#include <utility>

void Axe::SetSettings(const Settings& settings)
{
	settings_.damage = std::isfinite(settings.damage) ? std::clamp(settings.damage, 0.0f, 10000.0f) : 35.0f;
	settings_.range = std::isfinite(settings.range) ? std::clamp(settings.range, 0.5f, 10.0f) : Settings{}.range;
	const auto valid = [](float value, float fallback, float minimum, float maximum) {
		return std::isfinite(value) ? std::clamp(value, minimum, maximum) : fallback;
	};
	settings_.chargeMinDamage = valid(settings.chargeMinDamage, 45.0f, 0.0f, 10000.0f);
	settings_.chargeMaxDamage = (std::max)(settings_.chargeMinDamage, valid(settings.chargeMaxDamage, 90.0f, 0.0f, 10000.0f));
	settings_.chargeMinRadius = valid(settings.chargeMinRadius, 2.0f, 0.5f, 12.0f);
	settings_.chargeMaxRadius = (std::max)(settings_.chargeMinRadius, valid(settings.chargeMaxRadius, 4.0f, 0.5f, 12.0f));
	settings_.secondDamage = valid(settings.secondDamage, 40.0f, 0.0f, 10000.0f);
	settings_.finisherDamage = valid(settings.finisherDamage, 55.0f, 0.0f, 10000.0f);
}

void Axe::ResetCombo()
{
	comboStep_ = 0;
	comboRemaining_ = 0.0f;
}

void Axe::Reset()
{
	attacking_ = false;
	justStarted_ = false;
	hitWindow_ = false;
	elapsed_ = 0.0f;
	holding_ = false;
	heldSeconds_ = attackCharge_ = 0.0f;
	pendingShockwave_.reset();
	hitEnemies_.reset();
	pendingSlash_.reset();
	attackRecovery_ = 1.0f;
	attackSlash_ = false;
	ResetCombo();
	heldComboStep_ = 1;
	attackComboStep_ = 0;
}

void Axe::Cancel()
{
	ResetCombo();
	justStarted_ = false;
	hitWindow_ = false;
	holding_ = false;
	heldSeconds_ = 0.0f;
	pendingShockwave_.reset();
	if (attacking_) { elapsed_ = (std::max)(elapsed_, GetWindup() + kActive); }
	pendingSlash_.reset();
}

float Axe::GetChargeRatio() const
{
	return std::clamp((heldSeconds_ - kChargeStart) / (GetFullChargeSeconds() - kChargeStart), 0.0f, 1.0f);
}

float Axe::GetRaiseRatio() const
{
	return std::clamp(heldSeconds_ / kChargeStart, 0.0f, 1.0f);
}

std::optional<Axe::Shockwave> Axe::ConsumeShockwave()
{
	return std::exchange(pendingShockwave_, std::nullopt);
}

std::optional<Axe::SlashAttack> Axe::ConsumeSlashAttack()
{
	return std::exchange(pendingSlash_, std::nullopt);
}

void Axe::Update(float deltaSeconds, bool pressed, bool held, bool canUse)
{
	justStarted_ = false;
	hitWindow_ = false;
	pendingShockwave_.reset();
	pendingSlash_.reset();
	const float seconds = (std::max)(0.0f, deltaSeconds);
	if (attacking_)
	{
		const float previous = elapsed_;
		elapsed_ += seconds;
		// 判定時間を1フレームで飛び越した場合も、その区間の命中を1回は調べる。
		hitWindow_ = canUse && !IsChargedAttack() && elapsed_ >= GetWindup() && previous < GetWindup() + kActive;
		if (canUse && IsChargedAttack() && previous < GetWindup() && elapsed_ >= GetWindup())
		{
			pendingShockwave_ = Shockwave{attackCharge_, attack_.damage,
				attack_.chargeMinRadius + (attack_.chargeMaxRadius - attack_.chargeMinRadius) * attackCharge_, hitEnemies_};
		}
		if (canUse && attackSlash_ && previous < GetWindup() && elapsed_ >= GetWindup() &&
			(IsChargedAttack() || attackComboStep_ == 3))
		{
			pendingSlash_ = SlashAttack{IsChargedAttack() ? 4 : 1,
				attack_.damage * (IsChargedAttack() ? 0.65f : 0.8f), IsChargedAttack() ? 6.0f + attackCharge_ * 6.0f : 8.0f, hitEnemies_};
			// 近距離は従来の円形衝撃波を優先し、弱い遠距離斬撃で先に消費しない。
			if (IsChargedAttack()) { pendingSlash_->innerRadius = pendingShockwave_->radius; }
		}
		if (elapsed_ >= GetDuration())
		{
			attacking_ = false;
			// 受付は硬直後に始める。長いフレームでは、終了後の経過分を引いて窓を延長しない。
			if (!IsChargedAttack() && comboStep_ != 0)
			{
				comboRemaining_ = (std::max)(0.0f, kComboWindow - (elapsed_ - GetDuration()));
				if (comboRemaining_ <= 0.0f) { ResetCombo(); }
			}
		}
		// このフレームが攻撃中なら、新しい押下は終了直後でも予約しない。
		if (!canUse) { Cancel(); }
		return;
	}
	comboRemaining_ = (std::max)(0.0f, comboRemaining_ - seconds);
	if (comboRemaining_ <= 0.0f) { ResetCombo(); }
	if (!canUse) { Cancel(); return; }
	if (pressed && held && !holding_)
	{
		holding_ = true;
		heldSeconds_ = 0.0f;
		heldComboStep_ = comboStep_ > 0 && comboStep_ < 3 ? comboStep_ + 1 : 1;
	}
	if (!holding_) { return; }
	if (held)
	{
		heldSeconds_ = (std::min)(GetFullChargeSeconds(), heldSeconds_ + seconds);
		if (GetChargeRatio() > 0.0f) { ResetCombo(); }
		return; // 最大まで溜めても自動発動せず、離すまで頭上で構える。
	}
	attack_ = settings_;
	attackCharge_ = GetChargeRatio();
	if (IsChargedAttack())
	{
		attackComboStep_ = 0;
		ResetCombo();
		attack_.damage = attack_.chargeMinDamage + (attack_.chargeMaxDamage - attack_.chargeMinDamage) * attackCharge_;
	}
	else
	{
		attackComboStep_ = heldComboStep_;
		comboStep_ = attackComboStep_;
		comboRemaining_ = 0.0f; // 攻撃中の連打は拾わず、受付は硬直が終わってから。
		attack_.damage = attackComboStep_ == 3 ? attack_.finisherDamage : attackComboStep_ == 2 ? attack_.secondDamage : attack_.damage;
	}
	// 通常コンボ・チャージ双方へ適用し、発動後の強化変更では上書きしない。
	attack_.damage *= modifiers_.damage;
	attack_.range *= modifiers_.axeArea;
	attack_.chargeMinRadius *= modifiers_.axeArea;
	attack_.chargeMaxRadius *= modifiers_.axeArea;
	holding_ = false;
	heldSeconds_ = 0.0f;
	hitEnemies_ = std::make_shared<std::unordered_set<uint64_t>>();
	attackRecovery_ = modifiers_.comboRecovery;
	attackSlash_ = modifiers_.axeSlash;
	elapsed_ = 0.0f;
	attacking_ = true;
	justStarted_ = true;
}

bool Axe::RegisterHit(uint64_t enemyId)
{
	return hitWindow_ && hitEnemies_ && hitEnemies_->insert(enemyId).second;
}
