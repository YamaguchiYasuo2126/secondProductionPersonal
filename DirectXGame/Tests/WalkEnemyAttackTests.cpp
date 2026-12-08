#include "../WalkEnemyAttack.h"
#include "../MeleeCollision.h"
#include "../PlayerVitality.h"
#include <cassert>
#include <iostream>
#include <limits>

int main()
{
	using State = WalkEnemyAttack::State;
	WalkEnemyAttack attack;
	attack.Reset(0.2f);
	attack.Update(10.0f, false); // 遠方で待った時間を反応待ちへ貯金しない。
	attack.Update(0.1f, true);
	assert(attack.GetState() == State::Chase);
	attack.Update(0.11f, true);
	assert(attack.GetState() == State::Windup && attack.GetSerial() == 1);
	assert(!attack.IsActiveThisFrame());
	attack.Update(0.4f, false); // 予告開始後に相手が逃げても、振り始めた行動は続ける。
	assert(attack.GetState() == State::Windup && !attack.IsActiveThisFrame());
	attack.Update(0.11f, false);
	assert(attack.GetState() == State::Active && attack.IsActiveThisFrame());
	attack.Update(0.2f, true);
	assert(attack.GetState() == State::Recovery && attack.IsActiveThisFrame());
	attack.Update(0.1f, true);
	assert(!attack.IsActiveThisFrame());
	attack.Update(1.0f, false);
	assert(attack.GetState() == State::Chase && attack.GetSerial() == 1);
	attack.Update(0.0f, true);
	attack.Update(-1.0f, true);
	attack.Update(std::numeric_limits<float>::quiet_NaN(), true);
	assert(attack.GetState() == State::Chase);
	attack.Reset();
	attack.Update(0.01f, true);
	attack.Update(0.8f, false); // 長いフレームでも判定期間を取りこぼさない。
	assert(attack.IsActiveThisFrame() && attack.GetState() == State::Recovery);

	assert(MeleeCollision::SectorHitsCircle(0, 1, 0, 1, WalkEnemyAttack::kRange, WalkEnemyAttack::kHalfAngle, 0.4f));
	assert(!MeleeCollision::SectorHitsCircle(0, -1, 0, 1, WalkEnemyAttack::kRange, WalkEnemyAttack::kHalfAngle, 0.4f));
	assert(!MeleeCollision::SectorHitsCircle(0, 2, 0, 1, WalkEnemyAttack::kRange, WalkEnemyAttack::kHalfAngle, 0.4f));
	PlayerVitality player;
	player.Reset();
	assert(!player.TakeDamage(WalkEnemyAttack::kDamage, true));
	assert(player.Hp() == 100); // 回避中はダメージを受けない。
	assert(player.TakeDamage(WalkEnemyAttack::kDamage, false));
	assert(player.Hp() == 92 && !player.TakeDamage(WalkEnemyAttack::kDamage, false));
	player.Update(0.81f);
	assert(player.TakeDamage(WalkEnemyAttack::kDamage, false) && player.Hp() == 84);
	std::cout << "PASS: walk enemy warning/active/recovery, reaction delay, long frames, sector, dodge and invulnerability\n";
}
