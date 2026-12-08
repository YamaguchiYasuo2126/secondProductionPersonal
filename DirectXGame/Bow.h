#pragma once

#include <optional>
#include "WeaponModifiers.h"

// 弓の入力・チャージ・3段コンボ・発射間隔を管理する。所持矢数の制限は設けない。
// 描画やキー番号には依存せず、シーンには確定した発射データだけを渡す。
class Bow {
public:
	// 調整用の攻撃力。将来の武器強化はこれらを基礎値として適用できる。
	struct AttackPower {
		float first = 10.0f;
		float second = 12.0f;
		float finisher = 20.0f;
		float chargeMin = 14.0f;
		float chargeMax = 35.0f;
	};
	const AttackPower& GetAttackPower() const { return attackPower_; }
	void SetAttackPower(const AttackPower& power);
	void SetModifiers(const WeaponModifiers& modifiers) { modifiers_ = modifiers; }
	// 発射時に確定する値。飛んだ矢は以後の溜め状態に影響されない。
	struct Shot {
		float chargeRatio = 0.0f; // 0 は通常射撃、1 は最大チャージ。
		float speed = 24.0f;      // ワールド単位/秒。
		float range = 28.0f;      // 発射位置からの最大距離。
		float visualScale = 0.25f;
		int comboStep = 0;        // 通常射撃は1～3、チャージ射撃は0。
		int arrowCount = 1;       // 1射の同時発射数。所持数とは別の武器強化値。
		float spreadRadians = 0.0f; // 扇の両端の角度差（ラジアン）。
		bool finisher = false;   // 通常3段目。長押しチャージとは別の短い引きから発射する。
		float impactScale = 1.0f; // 命中エフェクトの強さ。
		float damage = 0.0f;     // 発射時の攻撃力を固定する。飛行中の調整は反映しない。
		int ricochets = 0;       // 敵間跳弾の残り回数。発射時の強化を固定する。
	};

	static constexpr float kChargeStartSeconds = 0.3f; // この時間を越えるとチャージ性能が増え始める。
	static constexpr float kFullChargeSeconds = 1.0f;
	static constexpr float kShotInterval = 0.30f;
	static constexpr float kFinisherWindup = 0.07f;
	static constexpr float kFinisherRecovery = 0.16f;
	static constexpr float kComboWindow = 0.7f; // 発射から次の押下を受理するまでの秒数。

	// ゲーム開始時に入力・待ち時間・コンボを初期化する。
	void Reset();
	// pressed は押した瞬間、held は押し続け。回避中など canUse=false なら溜めを取り消す。
	void Update(float deltaSeconds, bool pressed, bool held, bool canUse = true);
	// 発射通知を一度だけ取得する。矢の生成自体はシーンが行う。
	std::optional<Shot> ConsumeShot();
	bool IsCharging() const { return isHolding_; }
	bool IsWindingUp() const { return windupShot_.has_value(); }
	float GetWindupRatio() const;
	int GetPreparingStep() const { return IsWindingUp() ? 3 : isHolding_ ? heldComboStep_ : 0; }
	float GetChargeRatio() const;
	float GetFullChargeSeconds() const { return kChargeStartSeconds + (kFullChargeSeconds - kChargeStartSeconds) * modifiers_.chargeTime; }
	// 通常コンボの成立段数と、次の押下を受け付ける残り秒数。待機時は両方0。
	int GetComboStep() const { return comboStep_; }
	float GetComboRemaining() const { return comboRemaining_; }

private:
	static constexpr float kChargedSpeed = 36.0f;
	static constexpr float kChargedRange = 42.0f;
	static constexpr float kChargedScale = 0.4f;

	float heldSeconds_ = 0.0f;
	float cooldownRemaining_ = 0.0f;
	int comboStep_ = 0; // 最後に成立した通常射撃の段数。3の次は1に戻る。
	float comboRemaining_ = 0.0f;
	int heldComboStep_ = 1; // 有効な押下時点で次の段数を確定する。
	bool isHolding_ = false; // 使用可能なタイミングで押し始めた入力だけを保持する。
	std::optional<Shot> pendingShot_;
	std::optional<Shot> windupShot_; // 有効な3段目入力から発射される予定の一射。
	float windupRemaining_ = 0.0f;
	AttackPower attackPower_;
	WeaponModifiers modifiers_;

	void ResetCombo();
	void Fire(const Shot& shot); // 発射したフレームで威力・同時発射数・待ち時間を確定する。
};
