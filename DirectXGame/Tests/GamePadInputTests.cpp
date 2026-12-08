#include "../GamePadInput.h"
#include "../WeaponRingInput.h"
#include <cassert>
#include <cmath>
#include <initializer_list>

namespace {
float Length(KamataEngine::Vector2 v) { return std::sqrt(v.x * v.x + v.y * v.y); }
bool Near(float a, float b) { return std::abs(a - b) < 0.001f; }
// 実機を使わず、Playerと同じ合成入力を武器・リングへ渡す。
struct Replay {
	WeaponController weapons;
	WeaponRingInput ring;
	XINPUT_STATE previous{};
	bool previousConnected = true, held = false;
	Replay() { weapons.Reset(); }
	void Step(XINPUT_STATE current, float seconds = 0.016f, bool connected = true)
	{
		const auto pad = GamePadInput::DecodeFrame(current, connected, previous, previousConnected);
		WeaponRingInput::Frame menu;
		menu.pad = pad;
		const bool ringOwnsActions = ring.Update(weapons, menu);
		const auto attack = GamePadInput::CombineAttack(false, false, pad, held);
		held = attack.held;
		const float worldSeconds = seconds * (weapons.IsSelecting() ? 0.2f : 1.0f);
		weapons.Update(worldSeconds, attack.pressed, attack.held, !ringOwnsActions && !pad.disconnected && !pad.dodgePressed, {0.0f, 1.0f});
		previous = current;
		previousConnected = connected;
	}
};
}

int main()
{
	XINPUT_STATE neutral{}, raw{};
	raw.Gamepad.sThumbLX = raw.Gamepad.sThumbLY = 5000;
	raw.Gamepad.sThumbRX = XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE;
	auto pad = GamePadInput::DecodeFrame(raw, true, neutral, true);
	assert(Length(pad.movement) == 0.0f && Length(pad.ringDirection) == 0.0f);
	raw = {};
	raw.Gamepad.sThumbLX = (XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE + 32767) / 2;
	pad = GamePadInput::DecodeFrame(raw, true, neutral, true);
	assert(pad.movement.x > 0.49f && pad.movement.x < 0.51f);
	raw.Gamepad.sThumbLX = raw.Gamepad.sThumbLY = 32767;
	pad = GamePadInput::DecodeFrame(raw, true, neutral, true);
	assert(Near(Length(pad.movement), 1.0f) && Near(pad.movement.x, pad.movement.y));
	raw.Gamepad.sThumbLX = -32768;
	raw.Gamepad.sThumbLY = 0;
	pad = GamePadInput::DecodeFrame(raw, true, neutral, true);
	assert(Near(pad.movement.x, -1.0f));
	raw.Gamepad.sThumbLX = 0;
	raw.Gamepad.sThumbLY = 32767;
	raw.Gamepad.sThumbRX = XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE + 1;
	pad = GamePadInput::DecodeFrame(raw, true, neutral, true);
	assert(Near(pad.movement.y, 1.0f) && Near(pad.ringDirection.x, 1.0f));
	// 押下・保持・接続時の保持・切断を区別する。
	raw = {};
	raw.Gamepad.wButtons = XINPUT_GAMEPAD_X | XINPUT_GAMEPAD_RIGHT_SHOULDER | XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B;
	pad = GamePadInput::DecodeFrame(raw, true, neutral, true);
	assert(pad.attackPressed && pad.attackHeld && pad.dodgePressed && pad.ringPressed && pad.ringHeld && pad.cancelPressed && pad.confirmPressed);
	assert(!GamePadInput::CombineAttack(false, true, pad, true).pressed);
	assert(GamePadInput::CombineAttack(false, false, pad, true).held); // SPACEを離してもX保持中は継続。
	pad = GamePadInput::DecodeFrame(raw, true, raw, true);
	assert(!pad.attackPressed && pad.attackHeld && !pad.dodgePressed && !pad.ringPressed);
	pad = GamePadInput::DecodeFrame(raw, true, neutral, false);
	assert(pad.attackHeld && !pad.attackPressed && !pad.ringPressed && !pad.dodgePressed && !pad.confirmPressed);
	assert(!GamePadInput::CombineAttack(false, false, pad, false).pressed);
	pad = GamePadInput::DecodeFrame(raw, false, raw, true);
	assert(pad.disconnected && !pad.connected && !pad.attackHeld && !pad.ringHeld && Length(pad.movement) == 0.0f);

	Replay replay;
	raw = {};
	raw.Gamepad.wButtons = XINPUT_GAMEPAD_X;
	replay.Step(raw, 0.4f);
	assert(replay.weapons.GetBow().IsCharging());
	replay.Step(neutral);
	assert(replay.weapons.PeekBowShot() && replay.weapons.PeekBowShot()->chargeRatio > 0.0f);
	replay.weapons.ConsumeBowShot();
	replay.Step(raw);
	replay.Step(neutral);
	assert(!replay.weapons.ConsumeBowShot()); // 発射待ち中の連打を予約しない。
	// LB＋右スティックで斧を選び、X保持中に閉じても勝手に振らない。
	raw.Gamepad.wButtons = XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_X;
	replay.Step(raw);
	assert(replay.weapons.IsSelecting() && replay.ring.UsesGamepad());
	raw.Gamepad.sThumbRX = 32767;
	replay.Step(raw);
	assert(replay.weapons.GetPreview() == WeaponType::Axe && replay.weapons.GetEquipped() == WeaponType::Bow);
	raw.Gamepad.wButtons = XINPUT_GAMEPAD_X;
	replay.Step(raw);
	assert(!replay.weapons.IsSelecting() && replay.weapons.GetEquipped() == WeaponType::Axe);
	replay.Step(raw);
	assert(!replay.weapons.GetAxe().IsAttacking());
	replay.Step(neutral);
	replay.Step(raw);
	replay.Step(neutral);
	assert(replay.weapons.GetAxe().JustStarted());
	// 左スティックでは選ばず、右スティックの選択は中央へ戻しても保持する。
	raw = {};
	raw.Gamepad.wButtons = XINPUT_GAMEPAD_LEFT_SHOULDER;
	raw.Gamepad.sThumbLX = -32768;
	replay.Step(raw);
	assert(replay.weapons.GetPreview() == WeaponType::Axe);
	raw.Gamepad.sThumbRX = -32768;
	replay.Step(raw);
	raw.Gamepad.sThumbRX = 0;
	replay.Step(raw);
	assert(replay.weapons.GetPreview() == WeaponType::Bow);
	raw.Gamepad.wButtons |= XINPUT_GAMEPAD_B;
	replay.Step(raw);
	assert(!replay.weapons.IsSelecting() && replay.weapons.GetEquipped() == WeaponType::Axe);
	replay.Step(raw);
	assert(!replay.weapons.IsSelecting()); // LB保持中は開き直さない。
	replay.Step(neutral);
	raw.Gamepad.wButtons = XINPUT_GAMEPAD_LEFT_SHOULDER;
	raw.Gamepad.sThumbRX = -32768;
	replay.Step(raw);
	replay.Step(neutral);
	assert(replay.weapons.GetEquipped() == WeaponType::Bow);
	replay.Step(neutral);
	raw = {};
	raw.Gamepad.wButtons = XINPUT_GAMEPAD_X;
	replay.Step(raw, 0.4f);
	assert(replay.weapons.GetBow().IsCharging());
	raw.Gamepad.wButtons |= XINPUT_GAMEPAD_RIGHT_SHOULDER;
	replay.Step(raw);
	assert(!replay.weapons.GetBow().IsCharging() && !replay.weapons.ConsumeBowShot()); // RB回避で溜めを中断。
	raw.Gamepad.wButtons = XINPUT_GAMEPAD_X;
	replay.Step(raw, 0.4f);
	assert(!replay.weapons.GetBow().IsCharging()); // 回避後の保持は新しい溜めにしない。
	replay.Step(neutral);
	replay.Step(raw, 0.4f);
	replay.Step(raw, 0.016f, false);
	assert(!replay.weapons.GetBow().IsCharging() && !replay.weapons.ConsumeBowShot());
	replay.Step(raw);
	assert(!replay.weapons.GetBow().IsCharging()); // 再接続時のX保持は開始入力にしない。
	replay.Step(neutral);
	raw.Gamepad.wButtons = XINPUT_GAMEPAD_LEFT_SHOULDER;
	replay.Step(raw);
	replay.Step(raw, 0.016f, false);
	assert(!replay.weapons.IsSelecting()); // 切断は選択を確定しない。

	// TabとLBを併用しても、開いた側のボタンだけで確定する。
	WeaponController weapons;
	weapons.Reset();
	WeaponRingInput ring;
	WeaponRingInput::Frame frame;
	frame.keyboardPressed = frame.keyboardHeld = true;
	frame.pad.connected = frame.pad.ringPressed = frame.pad.ringHeld = true;
	assert(ring.Update(weapons, frame) && !ring.UsesGamepad());
	frame.keyboardPressed = false;
	frame.pad.ringPressed = frame.pad.ringHeld = false;
	assert(ring.Update(weapons, frame) && weapons.IsSelecting());
	frame.keyboardHeld = false;
	assert(ring.Update(weapons, frame) && !weapons.IsSelecting());
	frame.pad.ringPressed = frame.pad.ringHeld = true;
	frame.keyboardHeld = true;
	assert(ring.Update(weapons, frame) && ring.UsesGamepad());
	frame.pad.ringPressed = frame.pad.ringHeld = false;
	assert(ring.Update(weapons, frame) && !weapons.IsSelecting());
	frame.pad.ringPressed = frame.pad.ringHeld = true;
	ring.Update(weapons, frame);
	frame.controlsEnabled = false;
	assert(ring.Update(weapons, frame) && !weapons.IsSelecting());
	// パッドXの短押しでも通常3段がつながる。待ち時間後に押し直す。
	Replay combo;
	combo.weapons.BeginSelection();
	combo.weapons.PreviewSelection(WeaponType::Axe);
	combo.weapons.ConfirmSelection();
	combo.Step(neutral);
	raw = {};
	raw.Gamepad.wButtons = XINPUT_GAMEPAD_X;
	for (int step : {1, 2, 3, 1})
	{
		combo.Step(raw, 0.03f);
		combo.Step(neutral, 0.01f);
		assert(combo.weapons.GetAxe().GetAttackComboStep() == step);
		combo.Step(neutral, combo.weapons.GetAxe().GetDuration() + 0.02f);
	}
}
