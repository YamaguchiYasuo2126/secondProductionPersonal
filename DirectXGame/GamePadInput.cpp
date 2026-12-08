#include "GamePadInput.h"

#include <algorithm>
#include <cmath>

#pragma comment(lib, "xinput.lib")

namespace {
KamataEngine::Vector2 ReadStick(SHORT rawX, SHORT rawY, SHORT rawDeadZone, bool directionOnly)
{
	const float x = static_cast<float>(rawX);
	const float y = static_cast<float>(rawY);
	const float length = std::sqrt(x * x + y * y);
	const float deadZone = static_cast<float>(rawDeadZone);
	if (length <= deadZone) { return {}; }
	// 円形の遊びから最大入力までを0～1に変換する。-32768や斜めの最大入力も1以内に収める。
	const float strength = directionOnly ? 1.0f : std::clamp((length - deadZone) / (32767.0f - deadZone), 0.0f, 1.0f);
	return {x / length * strength, y / length * strength};
}
}

void GamePadInput::Reset()
{
	previous_ = {};
	previousConnected_ = false;
	frame_ = {};
}

void GamePadInput::Update(bool controlsEnabled)
{
	XINPUT_STATE current{};
	// エンジンの起動時一覧に依存せず、1Pの接続・切断を毎フレーム確認する。
	const bool connected = XInputGetState(0, &current) == ERROR_SUCCESS;
	frame_ = DecodeFrame(current, connected, previous_, previousConnected_);
	if (!controlsEnabled) { frame_ = {}; frame_.connected = connected; }
	previous_ = current;
	previousConnected_ = connected;
}

GamePadInput::Frame GamePadInput::DecodeFrame(const XINPUT_STATE& current, bool connected,
	const XINPUT_STATE& previous, bool previousConnected)
{
	Frame frame;
	frame.connected = connected;
	frame.disconnected = !connected && previousConnected;
	if (!connected) { return frame; }
	const WORD buttons = current.Gamepad.wButtons;
	// 接続時に保持されていたボタンでは攻撃・回避・メニュー開始を起こさず、押し直しを待つ。
	const WORD pressed = previousConnected ? static_cast<WORD>(buttons & ~previous.Gamepad.wButtons) : 0;
	frame.movement = ReadStick(current.Gamepad.sThumbLX, current.Gamepad.sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE, false);
	frame.ringDirection = ReadStick(current.Gamepad.sThumbRX, current.Gamepad.sThumbRY, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE, true);
	frame.attackPressed = (pressed & XINPUT_GAMEPAD_X) != 0;
	frame.attackHeld = (buttons & XINPUT_GAMEPAD_X) != 0;
	frame.dodgePressed = (pressed & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0;
	frame.ringPressed = (pressed & XINPUT_GAMEPAD_LEFT_SHOULDER) != 0;
	frame.ringHeld = (buttons & XINPUT_GAMEPAD_LEFT_SHOULDER) != 0;
	frame.cancelPressed = (pressed & XINPUT_GAMEPAD_B) != 0;
	frame.confirmPressed = (pressed & XINPUT_GAMEPAD_A) != 0;
	frame.confirmHeld = (buttons & XINPUT_GAMEPAD_A) != 0;
	return frame;
}

GamePadInput::AttackButton GamePadInput::CombineAttack(bool keyboardPressed, bool keyboardHeld,
	const Frame& pad, bool previouslyHeld)
{
	const bool held = keyboardHeld || pad.attackHeld;
	return {held && !previouslyHeld && (keyboardPressed || pad.attackPressed), held};
}
