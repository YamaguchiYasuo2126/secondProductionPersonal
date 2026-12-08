#pragma once

#include "WeaponModifiers.h"
#include <cstddef>

// 1回のプレイで獲得した強化。選択UI・武器・フェーズの実体は所有しない。
class RunProgress {
public:
	enum class Upgrade { Multishot, ComboTempo, Focus, Ricochet, AxeSlash, Insight };
	static Upgrade Choice(int index, bool boss) { return static_cast<Upgrade>(index + (boss ? 3 : 0)); }
	void Reset() { *this = RunProgress{}; }
	void OpenReward(bool boss) { if (!choosing_) { choosing_ = true; bossReward_ = boss; } }
	// 開いている報酬を1回だけ確定する。通常は手触り、ボスは攻撃・回避の性質を変える。
	bool Choose(Upgrade upgrade);
	bool CanChoose(Upgrade upgrade) const
	{
		if (static_cast<int>(upgrade) < 0 || static_cast<int>(upgrade) > 5 ||
			(static_cast<int>(upgrade) >= 3) != bossReward_) { return false; }
		switch (upgrade)
		{
		case Upgrade::Multishot: return modifiers_.extraArrows < 8;
		case Upgrade::ComboTempo: return tempoLevel_ < 3;
		case Upgrade::Focus: return focusLevel_ < 3;
		case Upgrade::Ricochet: return !modifiers_.ricochet;
		case Upgrade::AxeSlash: return !modifiers_.axeSlash;
		case Upgrade::Insight: return !modifiers_.insight;
		}
		return false;
	}
	bool IsChoosing() const { return choosing_; }
	bool IsBossReward() const { return bossReward_; }
	const WeaponModifiers& GetModifiers() const { return modifiers_; }
	std::size_t GetRewardCount() const { return rewards_; }

private:
	WeaponModifiers modifiers_;
	bool choosing_ = false;
	bool bossReward_ = false;
	std::size_t rewards_ = 0;
	int tempoLevel_ = 0, focusLevel_ = 0;
};
