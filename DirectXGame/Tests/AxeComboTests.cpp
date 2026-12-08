#include "../Axe.h"
#include "../WeaponController.h"
#include <cassert>
#include <cmath>
#include <initializer_list>
#include <limits>

namespace {
bool Near(float a, float b) { return std::abs(a - b) < 0.001f; }
void Fresh(Axe& axe) { axe.SetSettings(Axe::Settings{}); axe.Reset(); }
void Tap(Axe& axe) { axe.Update(0.03f, true, true); axe.Update(0.01f, false, false); }
void Finish(Axe& axe) { axe.Update(axe.GetDuration() - axe.GetElapsed() + 0.02f, false, false); }
}

int main()
{
	Axe axe;
	Fresh(axe);
	// 同じ敵への命中済み一覧は各段で作り直す。3段目も通常攻撃だけで、衝撃波は出ない。
	for (int step : {1, 2, 3, 1})
	{
		Tap(axe);
		assert(axe.JustStarted() && axe.GetAttackComboStep() == step && axe.GetComboStep() == step);
		assert(Near(axe.GetAttack().damage, step == 3 ? 55.0f : step == 2 ? 40.0f : 35.0f));
		assert(axe.GetAttack().range == 1.25f && Axe::kHalfAngleDegrees == 55.0f);
		assert(Near(axe.GetWindup(), step == 3 ? 0.12f : step == 2 ? 0.07f : 0.08f));
		axe.Update(axe.GetWindup() + 0.01f, false, false);
		assert(axe.IsHitWindow() && axe.RegisterHit(77) && !axe.RegisterHit(77));
		assert(!axe.ConsumeShockwave());
		Finish(axe);
		assert(!axe.IsAttacking() && axe.GetComboRemaining() > 0.6f);
	}
	// 発動後に調整しても、その一振りの攻撃力は変えない。
	Tap(axe);
	assert(axe.GetAttackComboStep() == 2 && axe.GetAttack().damage == 40.0f);
	auto settings = axe.GetSettings();
	settings.secondDamage = 99.0f;
	settings.finisherDamage = 130.0f;
	axe.SetSettings(settings);
	assert(axe.GetAttack().damage == 40.0f);
	Finish(axe);
	Tap(axe);
	assert(axe.GetAttackComboStep() == 3 && axe.GetAttack().damage == 130.0f);

	// 硬直が終わるフレームに押しても予約しない。保持・離しだけでは次段を開始しない。
	Fresh(axe);
	Tap(axe);
	axe.Update(axe.GetDuration(), true, true);
	assert(!axe.IsAttacking() && !axe.IsCharging());
	axe.Update(0.03f, false, true);
	axe.Update(0.01f, false, false);
	assert(!axe.JustStarted() && !axe.IsCharging());
	Tap(axe);
	assert(axe.GetAttackComboStep() == 2);
	Finish(axe);
	axe.Update(Axe::kComboWindow + 0.01f, false, false);
	assert(axe.GetComboStep() == 0 && axe.GetComboRemaining() == 0.0f);
	Tap(axe);
	assert(axe.GetAttackComboStep() == 1);

	// 受付内に受理した押下の段数は、その短押しを離すまでに窓が切れても維持する。
	Fresh(axe);
	Tap(axe);
	axe.Update(axe.GetDuration(), false, false);
	axe.Update(Axe::kComboWindow - 0.06f, false, false);
	axe.Update(0.02f, true, true);
	axe.Update(0.1f, false, true);
	axe.Update(0.01f, false, false);
	assert(axe.GetAttackComboStep() == 2 && !axe.IsChargedAttack());
	Finish(axe);
	// チャージへ移ると通常コンボを切り、チャージ後の通常攻撃は1段目から。
	axe.Update(0.6f, true, true);
	assert(axe.IsCharging() && axe.GetComboStep() == 0);
	axe.Update(0.01f, false, false);
	assert(axe.IsChargedAttack() && axe.GetAttackComboStep() == 0);
	Finish(axe);
	assert(axe.ConsumeShockwave());
	Tap(axe);
	assert(axe.GetAttackComboStep() == 1);

	// 中断でコンボは消すが、発動中だった2段目の硬直時間は別の値に変えない。
	Fresh(axe);
	Tap(axe); Finish(axe); Tap(axe);
	axe.Cancel();
	assert(axe.GetComboStep() == 0 && axe.GetComboRemaining() == 0.0f);
	assert(axe.GetAttackComboStep() == 2 && Near(axe.GetRecovery(), 0.12f));
	axe.Update(0.01f, true, true);
	assert(!axe.JustStarted());
	Finish(axe);
	Tap(axe);
	assert(axe.GetAttackComboStep() == 1);
	// 長いフレームで攻撃と受付時間の両方を通り過ぎた場合、窓を新しく作らない。
	axe.Update(axe.GetDuration() + Axe::kComboWindow + 0.1f, false, false);
	assert(axe.GetComboStep() == 0);
	settings = Axe::Settings{};
	settings.secondDamage = -1.0f;
	settings.finisherDamage = std::numeric_limits<float>::quiet_NaN();
	axe.SetSettings(settings);
	assert(axe.GetSettings().secondDamage == 0.0f && axe.GetSettings().finisherDamage == 55.0f);

	// リングによる武器切り替えでも受付をリセットする。
	WeaponController weapons;
	weapons.Reset();
	weapons.BeginSelection(); weapons.PreviewSelection(WeaponType::Axe); weapons.ConfirmSelection();
	weapons.Update(0.01f, false, false, true, {0.0f, 1.0f});
	weapons.Update(0.03f, true, true, true, {0.0f, 1.0f});
	weapons.Update(0.01f, false, false, true, {0.0f, 1.0f});
	weapons.Update(weapons.GetAxe().GetDuration() + 0.02f, false, false, true, {0.0f, 1.0f});
	assert(weapons.GetAxe().GetComboStep() == 1);
	weapons.BeginSelection();
	assert(weapons.GetAxe().GetComboStep() == 0 && weapons.GetAxe().GetComboRemaining() == 0.0f);
}
