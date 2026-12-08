#include "../BossBehavior.h"
#include "../PlayerVitality.h"
#include "../RunProgress.h"
#include "../UpgradeMenuInput.h"
#include "../Bow.h"
#include "../Axe.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main()
{
	BossBehavior boss;
	boss.Update(0.1f, 2.0f, false);
	assert(boss.GetState() == BossBehavior::State::Windup && !boss.IsRush());
	assert(!boss.IsActiveThisFrame());
	boss.Update(0.5f, 2, false);
	assert(!boss.IsActiveThisFrame());
	boss.Update(0.5f, 2, false);
	assert(boss.IsActiveThisFrame());
	boss.Update(2, 2, false);
	assert(boss.GetState() == BossBehavior::State::Chase);
	boss.Update(0.1f, 2, true);
	assert(boss.IsRush() && boss.GetAttackSerial() == 2);
	boss.Update(0.7f, 2, true);
	assert(boss.IsActiveThisFrame() && boss.GetRushMoveSeconds() > 0.0f);
	boss.Reset();
	assert(boss.GetState() == BossBehavior::State::Chase);

	PlayerVitality player;
	player.Reset();
	assert(!player.TakeDamage(20, true) && player.Hp() == 100);
	assert(player.TakeDamage(20, false) && player.Hp() == 80);
	assert(!player.TakeDamage(20, false));
	player.Update(0.81f);
	assert(player.TakeDamage(25, false) && player.Hp() == 55);
	player.Heal(30);
	assert(player.Hp() == 85);
	player.Heal(100);
	assert(player.Hp() == 100);
	player.Update(1);
	assert(player.TakeDamage(999, false) && player.IsDead());
	assert(!player.TakeDamage(5, false));
	player.Reset();
	assert(!player.IsDead() && !player.IsInvincible());

	RunProgress run;
	assert(!run.Choose(RunProgress::Upgrade::ComboTempo));
	run.OpenReward(false);
	assert(run.Choose(RunProgress::Upgrade::ComboTempo));
	assert(!run.Choose(RunProgress::Upgrade::ComboTempo));
	assert(run.GetModifiers().comboRecovery == 0.85f);
	run.OpenReward(false);
	assert(run.Choose(RunProgress::Upgrade::Multishot));
	run.OpenReward(true);
	assert(run.Choose(RunProgress::Upgrade::AxeSlash));
	assert(run.GetRewardCount() == 3 && run.GetModifiers().axeSlash);
	assert(run.GetModifiers().extraArrows == 1);

	UpgradeMenuInput input;
	input.Reset();
	UpgradeMenuInput::Frame frame;
	frame.confirmHeld = frame.confirmPressed = true;
	assert(!input.Update(frame)); // 開く前からの押下を消費しない。
	frame.confirmHeld = frame.confirmPressed = false;
	frame.directChoice = 2;
	assert(!input.Update(frame));
	frame.confirmPressed = frame.confirmHeld = true;
	assert(input.Update(frame) == RunProgress::Upgrade::Focus);
	assert(!input.Update(frame)); // 決定の二重適用も防ぐ。

	Bow bow;
	bow.Reset();
	bow.SetModifiers({1.5f, 2, 1.4f});
	bow.Update(0.02f, true, true);
	bow.Update(0.02f, false, false);
	const auto shot = bow.ConsumeShot();
	assert(shot && shot->arrowCount == 3 && shot->damage == bow.GetAttackPower().first * 1.5f);
	const float oldDamage = shot->damage;
	bow.SetModifiers({2, 3, 2});
	assert(shot->damage == oldDamage); // 発射済みの矢には強化変更を遡及しない。
	bow.Update(0.31f, false, false);
	bow.Update(1.0f, true, true);
	bow.Update(0, false, false);
	const auto charged = bow.ConsumeShot();
	assert(charged && charged->damage == bow.GetAttackPower().chargeMax * 2 && charged->arrowCount == 4);
	Axe axe;
	axe.SetModifiers({1.5f, 2, 1.4f});
	axe.Update(0.02f, true, true);
	axe.Update(0.02f, false, false);
	assert(axe.JustStarted());
	assert(std::abs(axe.GetAttack().range - axe.GetSettings().range * 1.4f) < 0.001f);
	assert(axe.GetAttack().damage == axe.GetSettings().damage * 1.5f);
	axe.Reset();
	axe.Update(1, true, true);
	axe.Update(0, false, false);
	axe.Update(Axe::kChargedWindup + 0.01f, false, false);
	const auto wave = axe.ConsumeShockwave();
	assert(wave && std::abs(wave->radius - axe.GetSettings().chargeMaxRadius * 1.4f) < 0.001f);
	assert(wave->damage == axe.GetSettings().chargeMaxDamage * 1.5f);
	for (int i = 0; i < 20; ++i) { run.OpenReward(false); run.Choose(RunProgress::Upgrade::Multishot); }
	assert(run.GetModifiers().extraArrows == 8);
	assert(!run.CanChoose(RunProgress::Upgrade::Multishot) && run.IsChoosing());
	assert(run.Choose(RunProgress::Upgrade::ComboTempo)); // 上限のカードを誤って消費せず他を選べる。
	run.Reset();
	assert(run.GetModifiers().damage == 1 && run.GetRewardCount() == 0);
	std::cout << "PASS: boss attacks, player HP/dodge/invulnerability, reward input, upgrades, attack snapshots, reset\n";
}
