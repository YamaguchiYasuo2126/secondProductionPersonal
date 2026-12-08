#pragma once

#include <cstdint>
#include <optional>
#include <unordered_set>
#include <memory>
#include "WeaponModifiers.h"

// 斧の一振りを管理する。入力予約はせず、命中判定の期間と一振り1回の命中だけを通知する。
class Axe {
public:
	struct Settings {
		float damage = 35.0f;
		float range = 1.25f; // プレイヤー中心からのワールド距離。
		float chargeMinDamage = 45.0f;
		float chargeMaxDamage = 90.0f;
		float chargeMinRadius = 2.0f;
		float chargeMaxRadius = 4.0f;
		float secondDamage = 40.0f; // 通常2段目。damageは従来と同じく通常1段目に使う。
		float finisherDamage = 55.0f; // 通常3段目。チャージ衝撃波とは別の近接攻撃。
	};
	// 着地したフレームだけ発行する通知。発生後の衝撃波は武器切り替えから独立して進む。
	using HitGroup = std::shared_ptr<std::unordered_set<uint64_t>>;
	struct Shockwave { float chargeRatio; float damage; float radius; HitGroup hits{}; };
	// 通常3段目は1方向、チャージ着地は4方向。シーンが飛翔体を生成する。
	struct SlashAttack { int count; float damage; float range; HitGroup hits; float innerRadius = 0; };
	static constexpr float kWindup = 0.08f;
	static constexpr float kActive = 0.1f;
	static constexpr float kRecovery = 0.16f;
	static constexpr float kHalfAngleDegrees = 55.0f;
	static constexpr float kChargeStart = 0.3f;
	static constexpr float kFullCharge = 1.0f;
	static constexpr float kChargedWindup = 0.24f;
	static constexpr float kChargedRecovery = 0.5f;
	static constexpr float kComboWindow = 0.65f; // 硬直終了から、次の押下を受け付けるまでのゲーム秒数。
	static constexpr float kSecondWindup = 0.07f;
	static constexpr float kSecondRecovery = 0.12f;
	static constexpr float kFinisherWindup = 0.12f;
	static constexpr float kFinisherRecovery = 0.23f;

	void Reset();
	void Update(float deltaSeconds, bool pressed, bool held, bool canUse = true);
	void Cancel(); // 待ち時間を残して攻撃だけ中断し、切り替え連打での高速化を防ぐ。
	bool IsAttacking() const { return attacking_; }
	bool JustStarted() const { return justStarted_; }
	bool IsCharging() const { return holding_; }
	float GetChargeRatio() const;
	float GetRaiseRatio() const; // 短押しでも急に頭上へ跳ねず、押し始めから徐々に持ち上げる見た目用の割合。
	bool IsChargedAttack() const { return attackCharge_ > 0.0f; }
	float GetAttackChargeRatio() const { return attackCharge_; }
	float GetWindup() const { return IsChargedAttack() ? kChargedWindup : attackComboStep_ == 3 ? kFinisherWindup : attackComboStep_ == 2 ? kSecondWindup : kWindup; }
	float GetRecovery() const { return IsChargedAttack() ? kChargedRecovery : (attackComboStep_ == 3 ? kFinisherRecovery : attackComboStep_ == 2 ? kSecondRecovery : kRecovery) * attackRecovery_; }
	float GetDuration() const { return GetWindup() + kActive + GetRecovery(); }
	int GetComboStep() const { return comboStep_; }
	float GetComboRemaining() const { return comboRemaining_; }
	int GetAttackComboStep() const { return attackComboStep_; } // 発動中の段数。キャンセルしても硬直時間の計算用に保持する。
	int GetPreparingStep() const { return holding_ ? heldComboStep_ : 0; }
	std::optional<Shockwave> ConsumeShockwave();
	std::optional<SlashAttack> ConsumeSlashAttack();
	float GetFullChargeSeconds() const { return kChargeStart + (kFullCharge - kChargeStart) * modifiers_.chargeTime; }
	float GetElapsed() const { return elapsed_; }
	bool IsHitWindow() const { return hitWindow_; }
	const Settings& GetSettings() const { return settings_; }
	void SetSettings(const Settings& settings);
	void SetModifiers(const WeaponModifiers& modifiers) { modifiers_ = modifiers; }
	// 振り始め時の攻撃力・範囲を固定する。
	const Settings& GetAttack() const { return attack_; }
	bool RegisterHit(uint64_t enemyId);

private:
	Settings settings_;
	Settings attack_;
	WeaponModifiers modifiers_;
	float elapsed_ = 0.0f;
	bool attacking_ = false;
	bool justStarted_ = false;
	bool hitWindow_ = false;
	bool holding_ = false;
	float heldSeconds_ = 0.0f;
	float attackCharge_ = 0.0f; // 離した時点のチャージ量。攻撃中の設定変更では書き換えない。
	int comboStep_ = 0; // 最後に成立した通常段数。次の押下は1→2→3→1と進める。
	float comboRemaining_ = 0.0f;
	int heldComboStep_ = 1; // 有効な押下で次段を確定し、離す前の受付時間切れでは変更しない。
	int attackComboStep_ = 0;
	std::optional<Shockwave> pendingShockwave_;
	std::optional<SlashAttack> pendingSlash_;
	HitGroup hitEnemies_; // 同じ一振りの近接・衝撃波・四方斬撃で共有して多重命中を防ぐ。
	float attackRecovery_ = 1.0f;
	bool attackSlash_ = false; // 振り始めに固定し、発動後の強化変更を反映しない。
	void ResetCombo();
};
