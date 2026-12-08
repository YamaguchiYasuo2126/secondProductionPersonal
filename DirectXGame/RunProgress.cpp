#include "RunProgress.h"
#include <algorithm>

bool RunProgress::Choose(Upgrade upgrade)
{
	if (!choosing_ || !CanChoose(upgrade)) { return false; }
	switch (upgrade)
	{
	case Upgrade::Multishot: ++modifiers_.extraArrows; break;
	case Upgrade::ComboTempo: modifiers_.comboRecovery = 1.0f - 0.15f * ++tempoLevel_; break;
	case Upgrade::Focus: modifiers_.chargeTime = 1.0f - 0.2f * ++focusLevel_; break;
	case Upgrade::Ricochet: modifiers_.ricochet = true; break;
	case Upgrade::AxeSlash: modifiers_.axeSlash = true; break;
	case Upgrade::Insight: modifiers_.insight = true; break;
	default: return false;
	}
	choosing_ = false;
	++rewards_;
	return true;
}
