#pragma once
#include "RunProgress.h"
#include <optional>

// 強化画面の入力規則。戦闘中の押しっぱなしによる自動決定を避ける。
class UpgradeMenuInput {
public:
	struct Frame {
		bool enabled = true;
		bool confirmHeld = false;
		bool confirmPressed = false;
		int directChoice = -1;
		int horizontal = 0; // キーの押下、またはスティックを倒した瞬間だけ±1。
	};
	void Reset(bool boss = false) { selected_ = 0; armed_ = false; boss_ = boss; }
	std::optional<RunProgress::Upgrade> Update(const Frame& frame)
	{
		if (!frame.enabled) { armed_ = false; return std::nullopt; }
		if (frame.directChoice >= 0 && frame.directChoice < 3) { selected_ = frame.directChoice; }
		else if (frame.horizontal != 0) { selected_ = (selected_ + (frame.horizontal > 0 ? 1 : 2)) % 3; }
		if (!armed_)
		{
			if (!frame.confirmHeld) { armed_ = true; }
			return std::nullopt;
		}
		if (frame.confirmPressed) { armed_ = false; return RunProgress::Choice(selected_, boss_); }
		return std::nullopt;
	}
	int GetSelected() const { return selected_; }
private:
	int selected_ = 0;
	bool armed_ = false;
	bool boss_ = false;
};
