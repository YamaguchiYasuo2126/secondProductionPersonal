#include "../RangedEnemyAttack.h"
#include <cassert>
#include <iostream>
#include <limits>

int main()
{
	using State = RangedEnemyAttack::State;
	RangedEnemyAttack attack;
	attack.Reset(0.3f);
	attack.Update(0.1f, true);
	assert(attack.GetState() == State::Move);
	attack.Update(0.21f, false);
	assert(attack.GetState() == State::Move); // 待機が終わっても壁越しには予告を始めない。
	attack.Update(0.01f, true);
	assert(attack.GetState() == State::Aim && !attack.JustFired());
	const auto serial = attack.GetSerial();
	attack.Update(0.6f, false);
	assert(!attack.JustFired() && attack.GetState() == State::Aim);
	attack.Update(0.11f, false);
	assert(attack.JustFired() && attack.GetState() == State::Recovery);
	assert(attack.GetSerial() == serial); // 予告後は相手が逃げても同じ行動を実行する。
	attack.Update(0.1f, true);
	assert(!attack.JustFired() && attack.GetState() == State::Recovery);
	attack.Update(1.3f, true);
	assert(attack.GetState() == State::Move);
	attack.Update(0.01f, true);
	assert(attack.GetSerial() == serial + 1);
	attack.Update(2.1f, false);
	assert(attack.JustFired() && attack.GetState() == State::Move); // 長いフレームでも1発を通知する。
	attack.Update(0, true);
	assert(!attack.JustFired());
	attack.Reset();
	attack.Update(std::numeric_limits<float>::quiet_NaN(), true);
	assert(attack.GetState() == State::Move);
	std::cout << "PASS: ranged windup, one shot, recovery, LOS gate, long frame and reset\n";
}
