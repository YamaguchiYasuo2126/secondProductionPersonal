#include "../Bow.h"

#include <cassert>
#include <algorithm>
#include <cmath>
#include <initializer_list>

int main()
{
	Bow bow;
	bow.Reset();
	// 短押しは離した瞬間に1回だけ発射する。
	bow.Update(0.25f, true, true); // 0.2秒を超えても新しい開始時間までは通常射撃。
	assert(bow.IsCharging() && !bow.ConsumeShot());
	bow.Update(0.01f, false, false);
	const auto normal = bow.ConsumeShot();
	assert(normal && normal->chargeRatio == 0.0f && normal->speed == 24.0f);
	assert(!bow.ConsumeShot());
	// 発射間隔中の押し直しは受け付けず、持ち続けても後から発射しない。
	bow.Update(0.01f, true, true);
	bow.Update(0.5f, false, true);
	bow.Update(0.01f, false, false);
	assert(!bow.ConsumeShot());
	// 最大まで溜めても離すまで矢を生成しない。最大性能で1本発射する。
	bow.Update(0.5f, true, true);
	bow.Update(0.5f, false, true);
	assert(bow.GetChargeRatio() == 1.0f && !bow.ConsumeShot());
	bow.Update(1.0f, false, true);
	assert(bow.GetChargeRatio() == 1.0f);
	bow.Update(0.01f, false, false);
	const auto charged = bow.ConsumeShot();
	assert(charged && charged->chargeRatio == 1.0f && charged->speed == 36.0f);
	assert(charged->range == 42.0f && charged->visualScale == 0.4f);
	// 中間チャージと、異なる刻み時間でも同じチャージ結果になることを確認。
	bow.Reset();
	bow.Update((Bow::kChargeStartSeconds + Bow::kFullChargeSeconds) * 0.5f, true, true);
	const float progress = bow.GetChargeRatio();
	assert(std::abs(progress - 0.5f) < 0.001f);
	bow.Reset();
	bow.Update(Bow::kChargeStartSeconds, true, true);
	bow.Update((Bow::kFullChargeSeconds - Bow::kChargeStartSeconds) * 0.5f, false, true);
	assert(std::abs(bow.GetChargeRatio() - progress) < 0.001f);
	// 回避などでキャンセルした溜めは、離しても発射しない。
	bow.Update(0.01f, false, true, false);
	bow.Update(0.5f, false, true);
	bow.Update(0.01f, false, false);
	assert(!bow.ConsumeShot());
	// 1→2→3→1段目と進むが、各段1本を発射する。3段目だけ短い予備動作がある。
	bow.Reset();
	for (const int expectedStep : {1, 2, 3, 1})
	{
		bow.Update((std::max)(Bow::kShotInterval, Bow::kFinisherRecovery) + 0.01f, false, false);
		bow.Update(0.01f, true, true);
		bow.Update(0.0f, false, false);
		if (expectedStep == 3)
		{
			assert(bow.IsWindingUp() && !bow.ConsumeShot());
			// 予備動作中の追加押下は拾わず、成立済みの一射だけを放つ。
			bow.Update(Bow::kFinisherWindup * 0.5f, true, true);
			assert(!bow.ConsumeShot());
			bow.Update(Bow::kFinisherWindup * 0.5f + 0.001f, false, false);
			assert(!bow.IsWindingUp());
		}
		const auto combo = bow.ConsumeShot();
		assert(combo && combo->comboStep == expectedStep && combo->arrowCount == 1);
		assert(combo->spreadRadians == 0.0f && combo->finisher == (expectedStep == 3));
		assert(combo->impactScale == (expectedStep == 3 ? 1.7f : 1.0f));
		assert(bow.GetComboStep() == expectedStep && bow.GetComboRemaining() > 0.0f);
	}
	// 待ち時間中の連打は段数を進めず、押し続けても遅れて発射しない。
	bow.Update(0.01f, true, true);
	bow.Update(Bow::kShotInterval + 0.01f, false, true);
	bow.Update(0.0f, false, false);
	assert(!bow.ConsumeShot() && bow.GetComboStep() == 1);
	// 受付時間を過ぎたら待機状態へ戻り、次の射撃は1段目。
	bow.Update(Bow::kComboWindow + 0.01f, false, false);
	assert(bow.GetComboStep() == 0 && bow.GetComboRemaining() == 0.0f);
	bow.Update(0.01f, true, true);
	bow.Update(0.0f, false, false);
	assert(bow.ConsumeShot()->comboStep == 1);
	// 押下の受理時点で段数を決めるため、短押し中に受付時間が切れても2段目になる。
	bow.Update(Bow::kComboWindow - 0.02f, false, false);
	bow.Update(0.1f, true, true); // このフレームでは受付時間を過ぎているので1段目。
	bow.Update(0.0f, false, false);
	assert(bow.ConsumeShot()->comboStep == 1);
	bow.Update(Bow::kComboWindow - 0.1f, false, false);
	bow.Update(0.01f, true, true);
	bow.Update(0.12f, false, true);
	bow.Update(0.0f, false, false);
	assert(bow.ConsumeShot()->comboStep == 2);
	// チャージ射撃と回避でコンボをリセットする。
	bow.Update(Bow::kShotInterval + 0.01f, false, false);
	bow.Update(Bow::kFullChargeSeconds, true, true);
	bow.Update(0.0f, false, false);
	const auto chargeAfterCombo = bow.ConsumeShot();
	assert(chargeAfterCombo && chargeAfterCombo->comboStep == 0 && chargeAfterCombo->arrowCount == 1);
	assert(bow.GetComboStep() == 0);
	bow.Update(Bow::kShotInterval + 0.01f, false, false);
	bow.Update(0.01f, true, true);
	bow.Update(0.0f, false, false);
	assert(bow.ConsumeShot()->comboStep == 1);
	bow.Update(0.01f, false, false, false);
	assert(bow.GetComboStep() == 0);
	// 3段目の引き中に回避した場合は後から発射しない。
	bow.Reset();
	for (int i = 0; i < 2; ++i)
	{
		bow.Update(Bow::kShotInterval + 0.01f, false, false);
		bow.Update(0.01f, true, true);
		bow.Update(0.0f, false, false);
		assert(bow.ConsumeShot());
	}
	bow.Update(Bow::kShotInterval + 0.01f, false, false);
	bow.Update(0.01f, true, true);
	bow.Update(0.0f, false, false);
	assert(bow.IsWindingUp() && bow.GetPreparingStep() == 3);
	bow.Update(0.01f, false, false, false);
	assert(!bow.IsWindingUp() && bow.GetComboStep() == 0);
	bow.Update(Bow::kFinisherWindup + 0.01f, false, false);
	assert(!bow.ConsumeShot());

	// 元の21射を大きく超えても、待ち時間を守れば通常・チャージ・多重射撃を続けられる。
	bow.Reset();
	bow.SetModifiers({1.0f, 2, 1.0f});
	for (int index = 0; index < 300; ++index)
	{
		bow.Update(Bow::kShotInterval + 0.01f, false, false);
		bow.Update(index % 5 == 0 ? Bow::kFullChargeSeconds : 0.01f, true, true);
		bow.Update(0.0f, false, false);
		if (bow.IsWindingUp()) { bow.Update(Bow::kFinisherWindup + 0.001f, false, false); }
		const auto unlimited = bow.ConsumeShot();
		assert(unlimited && unlimited->arrowCount == 3);
	}
	bow.SetModifiers({});
	// 調整した攻撃力が各段に設定され、全段で発射時の値を保持する。
	Bow::AttackPower power{7.0f, 11.0f, 23.0f, 15.0f, 45.0f};
	bow.SetAttackPower(power);
	bow.Reset();
	for (const int step : {1, 2, 3})
	{
		bow.Update((std::max)(Bow::kShotInterval, Bow::kFinisherRecovery) + 0.01f, false, false);
		bow.Update(0.01f, true, true);
		bow.Update(0.0f, false, false);
		if (step == 3) { bow.Update(Bow::kFinisherWindup + 0.01f, false, false); }
		const auto shot = bow.ConsumeShot();
		assert(shot && shot->damage == (step == 1 ? 7.0f : step == 2 ? 11.0f : 23.0f));
		Bow::AttackPower changed = power;
		changed.first = 99.0f;
		bow.SetAttackPower(changed);
		assert(shot->damage == (step == 1 ? 7.0f : step == 2 ? 11.0f : 23.0f));
		bow.SetAttackPower(power);
	}
	// チャージ威力は最小～最大で補間し、最大溜めで上限になる。
	bow.Reset();
	bow.Update((Bow::kChargeStartSeconds + Bow::kFullChargeSeconds) * 0.5f, true, true);
	bow.Update(0.0f, false, false);
	const auto halfCharge = bow.ConsumeShot();
	assert(halfCharge && std::abs(halfCharge->damage - 30.0f) < 0.001f);
	bow.Reset();
	bow.Update(Bow::kFullChargeSeconds, true, true);
	bow.Update(0.0f, false, false);
	const auto fullCharge = bow.ConsumeShot();
	assert(fullCharge && fullCharge->damage == 45.0f);
	// UIやファイルから負の値・最大未満の上限が来ても不正な攻撃力にしない。
	power.first = -5.0f;
	power.chargeMin = 30.0f;
	power.chargeMax = 10.0f;
	bow.SetAttackPower(power);
	assert(bow.GetAttackPower().first == 0.0f && bow.GetAttackPower().chargeMax == 30.0f);
}
