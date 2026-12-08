#include "../RunProgress.h"
#include "../UpgradeMenuInput.h"
#include "../Bow.h"
#include "../Axe.h"
#include "../AxeShockwaveState.h"
#include "../DodgeInsight.h"
#include <cassert>
#include <cmath>
#include <iostream>

namespace {
bool Near(float a, float b) { return std::abs(a - b) < 0.0001f; }
void Tap(Axe& axe) { axe.Update(0.02f, true, true); axe.Update(0, false, false); }
}

int main()
{
	using U = RunProgress::Upgrade;
	RunProgress run;
	run.OpenReward(false);
	assert(!run.Choose(U::AxeSlash)); // 報酬種別の取り違えを拒否する。
	assert(run.Choose(U::Multishot));
	for (int i = 0; i < 3; ++i) { run.OpenReward(false); assert(run.Choose(U::ComboTempo)); }
	run.OpenReward(false);
	assert(!run.Choose(U::ComboTempo) && run.IsChoosing());
	assert(run.Choose(U::Focus));
	assert(run.GetModifiers().extraArrows == 1 && Near(run.GetModifiers().comboRecovery, 0.55f));
	assert(run.GetModifiers().damage == 1 && run.GetModifiers().axeArea == 1);
	for (U upgrade : {U::Ricochet, U::AxeSlash, U::Insight})
	{
		run.OpenReward(true);
		assert(run.Choose(upgrade));
	}
	run.OpenReward(true);
	assert(!run.Choose(U::Insight));
	run.Reset();
	assert(!run.GetModifiers().ricochet && !run.GetModifiers().axeSlash && !run.GetModifiers().insight);

	UpgradeMenuInput menu;
	menu.Reset(true);
	UpgradeMenuInput::Frame frame;
	frame.directChoice = 1;
	assert(!menu.Update(frame));
	frame.confirmHeld = frame.confirmPressed = true;
	assert(menu.Update(frame) == U::AxeSlash);
	menu.Reset(false);
	frame.confirmHeld = frame.confirmPressed = false;
	assert(!menu.Update(frame));
	frame.confirmHeld = frame.confirmPressed = true;
	assert(menu.Update(frame) == U::ComboTempo);

	WeaponModifiers mods;
	mods.comboRecovery = 0.85f; mods.chargeTime = 0.8f; mods.ricochet = mods.axeSlash = true;
	Bow bow;
	bow.SetModifiers(mods);
	assert(Near(bow.GetFullChargeSeconds(), 0.86f));
	bow.Update(0.29f, true, true);
	assert(bow.GetChargeRatio() == 0);
	bow.Update(0, false, false);
	assert(bow.ConsumeShot()->ricochets == 1);
	bow.Update(0.20f, false, false);
	bow.Update(0.01f, true, true); // 残り硬直中の入力を予約しない。
	bow.Update(0, false, false);
	assert(!bow.ConsumeShot());
	bow.Update(0.05f, false, false);
	bow.Update(0.01f, true, true);
	bow.Update(0, false, false);
	assert(bow.ConsumeShot()->comboStep == 2); // 基礎0.30秒より早く次段を開始できる。
	bow.Reset();
	bow.Update(0.86f, true, true);
	assert(Near(bow.GetChargeRatio(), 1));

	Axe axe;
	axe.SetModifiers(mods);
	assert(Near(axe.GetFullChargeSeconds(), 0.86f));
	for (int step = 1; step <= 3; ++step)
	{
		Tap(axe);
		assert(axe.GetAttackComboStep() == step && axe.GetAttack().range == axe.GetSettings().range);
		if (step == 1) { assert(Near(axe.GetRecovery(), Axe::kRecovery * 0.85f)); }
		axe.Update(axe.GetWindup() + 0.001f, false, false);
		const auto slash = axe.ConsumeSlashAttack();
		assert((step == 3) == slash.has_value());
		if (slash)
		{
			assert(slash->count == 1 && slash->range == 8 && slash->hits);
			assert(axe.RegisterHit(77));
			assert(slash->hits->contains(77));
		}
		assert(!axe.ConsumeSlashAttack());
		axe.Update(axe.GetDuration(), false, false);
	}
	axe.Reset();
	axe.Update(0.86f, true, true);
	axe.Update(0, false, false);
	axe.Update(Axe::kChargedWindup + 0.01f, false, false);
	const auto wave = axe.ConsumeShockwave();
	const auto slash = axe.ConsumeSlashAttack();
	assert(wave && slash && slash->count == 4 && Near(slash->range, 12));
	assert(wave->hits == slash->hits && Near(slash->innerRadius, wave->radius));
	AxeShockwaveState state(*wave);
	assert(state.RegisterHit(88) && !slash->hits->insert(88).second);
	axe.Reset();
	Tap(axe); axe.Cancel(); axe.Update(1, false, false);
	assert(!axe.ConsumeSlashAttack() && !axe.ConsumeShockwave());

	DodgeInsight insight;
	insight.BeginDodge(); assert(!insight.AvoidAttack());
	insight.SetEnabled(true);
	insight.BeginDodge(); insight.Update(0.13f, 0.13f); assert(!insight.AvoidAttack());
	insight.BeginDodge(); insight.Update(0.05f, 0.05f); assert(insight.AvoidAttack());
	assert(insight.IsActive() && Near(insight.EnemyScale(1), 0.3f) && Near(insight.EnemyScale(0.2f), 0.2f));
	assert(!insight.AvoidAttack()); // 連続接触で延長しない。
	insight.Update(0.1f, 0.5f);
	assert(insight.IsActive() && Near(insight.Remaining(), 0.3f));
	insight.Update(0.1f, 0.31f);
	assert(!insight.IsActive());
	insight.BeginDodge(); assert(!insight.AvoidAttack());
	insight.Update(3, 3); insight.BeginDodge(); assert(insight.AvoidAttack());
	insight.Reset(); assert(!insight.IsActive() && insight.Cooldown() == 0);
	std::cout << "PASS: reward pools/caps, UI mapping, tempo, charge threshold, slash events/shared hits, perfect dodge timing\n";
}
