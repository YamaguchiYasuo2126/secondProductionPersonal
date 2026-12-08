#pragma once

#include "GamePadInput.h"
#include "WeaponController.h"

// 描画・実機読み込みから独立したリングの操作規則。開いた入力のボタンを離すまで候補選択を続ける。
class WeaponRingInput {
public:
	struct Frame {
		bool controlsEnabled = true;
		bool keyboardPressed = false;
		bool keyboardHeld = false;
		bool cancelPressed = false;
		bool leftPressed = false;
		bool rightPressed = false;
		bool pointerMoved = false;
		float pointerX = 0.0f;
		float pointerY = 0.0f;
		GamePadInput::Frame pad;
	};
	bool UsesGamepad() const { return source_ == Source::Gamepad; }

	// trueなら開閉フレームを含めて攻撃・回避の開始を抑制する。移動や時間の更新は継続する。
	bool Update(WeaponController& weapons, const Frame& input)
	{
		const bool wasOpen = weapons.IsSelecting();
		if (!input.controlsEnabled)
		{
			weapons.CancelSelection();
			return wasOpen;
		}
		const bool keyboardOpened = !wasOpen && input.keyboardPressed;
		const bool padOpened = !wasOpen && !keyboardOpened && input.pad.ringPressed;
		const bool opened = keyboardOpened || padOpened;
		if (opened)
		{
			source_ = padOpened ? Source::Gamepad : Source::Keyboard;
			weapons.BeginSelection();
		}
		if (!weapons.IsSelecting()) { return false; }
		if (input.cancelPressed || input.pad.cancelPressed || (UsesGamepad() && !input.pad.connected))
		{
			weapons.CancelSelection();
			return true;
		}
		if (UsesGamepad())
		{
			// 右スティックは単位方向。中央へ戻しても候補を保持する。
			weapons.PreviewFromPointer(input.pad.ringDirection.x * 132.0f, -input.pad.ringDirection.y * 132.0f);
			if (!input.pad.ringHeld) { weapons.ConfirmSelection(); }
		}
		else
		{
			// 開いた時点のマウス位置では装備を変更しない。
			if (!opened && input.pointerMoved) { weapons.PreviewFromPointer(input.pointerX, input.pointerY); }
			if (input.leftPressed) { weapons.PreviewSelection(WeaponType::Bow); }
			if (input.rightPressed) { weapons.PreviewSelection(WeaponType::Axe); }
			if (!input.keyboardHeld) { weapons.ConfirmSelection(); }
		}
		return true;
	}

private:
	enum class Source { Keyboard, Gamepad };
	Source source_ = Source::Keyboard;
};
