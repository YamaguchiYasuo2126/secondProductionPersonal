#include "../GameTime.h"
#include "../WeaponRingInput.h"

#include <cassert>
#include <cmath>

namespace {
bool Near(float a, float b) { return std::abs(a - b) < 0.0001f; }
}

int main()
{
	// 初回の基準フレームを使い、実時間に依存せず2種類の時間の進行を確認する。
	GameTime::Initialize();
	GameTime::BeginFrame();
	const float uiSeconds = GameTime::GetUnscaledDeltaSeconds();
	WeaponController weapons;
	weapons.Reset();
	weapons.Update(uiSeconds, true, true, true, {0.0f, 1.0f});
	weapons.Update(uiSeconds, false, false, true, {0.0f, 1.0f});
	assert(weapons.ConsumeBowShot());

	WeaponRingInput ring;
	WeaponRingInput::Frame input;
	input.keyboardPressed = input.keyboardHeld = true;
	assert(ring.Update(weapons, input) && weapons.IsSelecting());
	GameTime::SetTimeScale(0.2f);
	assert(Near(GameTime::GetDeltaSeconds(), uiSeconds * 0.2f));
	assert(Near(GameTime::GetUnscaledDeltaSeconds(), uiSeconds));
	// 時間倍率が小さくても、候補は1回の入力で直ちに切り替わる。
	input.keyboardPressed = false;
	input.rightPressed = true;
	assert(ring.Update(weapons, input) && weapons.GetPreview() == WeaponType::Axe);
	input.rightPressed = false;
	for (int frame = 0; frame < 760; ++frame)
	{
		weapons.Update(GameTime::GetDeltaSeconds(), true, true, true, {0.0f, 1.0f});
		assert(!weapons.ConsumeBowShot() && !weapons.GetAxe().IsHitWindow());
	}
	// 長く選択していても、決定までは攻撃を開始しない。
	input.keyboardHeld = false;
	assert(ring.Update(weapons, input) && weapons.GetEquipped() == WeaponType::Axe);
	GameTime::SetTimeScale(weapons.IsSelecting() ? 0.2f : 1.0f);
	assert(Near(GameTime::GetDeltaSeconds(), uiSeconds));

	// 斧の中断後の硬直も、世界と同じスロー時間で終わる。
	weapons.Update(uiSeconds, false, false, true, {0.0f, 1.0f});
	weapons.Update(uiSeconds, true, true, true, {0.0f, 1.0f});
	weapons.Update(uiSeconds, false, false, true, {0.0f, 1.0f});
	assert(weapons.GetAxe().JustStarted());
	input.keyboardPressed = input.keyboardHeld = true;
	ring.Update(weapons, input);
	GameTime::SetTimeScale(0.2f);
	const float start = weapons.GetAxe().GetElapsed();
	for (int frame = 0; frame < 10; ++frame) { weapons.Update(GameTime::GetDeltaSeconds(), false, false, true, {0.0f, 1.0f}); }
	assert(Near(weapons.GetAxe().GetElapsed(), start + uiSeconds * 0.2f * 10.0f));
	assert(weapons.GetAxe().IsAttacking() && !weapons.GetAxe().IsHitWindow());
	// フォーカスを失った場合も、閉じたことを同じフレームで判定して通常速度へ戻せる。
	input.controlsEnabled = false;
	assert(ring.Update(weapons, input) && !weapons.IsSelecting());
	GameTime::SetTimeScale(weapons.IsSelecting() ? 0.2f : 1.0f);
	assert(GameTime::GetTimeScale() == 1.0f);
}
