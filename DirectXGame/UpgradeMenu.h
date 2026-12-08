#pragma once
#include "KamataEngine.h"
#include "RunProgress.h"
#include "UpgradeMenuInput.h"
#include <memory>

// フェーズ報酬の表示と入力。成長値はRunProgressが所有し、ここでは変更しない。
class UpgradeMenu {
public:
	void Initialize(uint32_t whiteTexture);
	void Open(bool boss = false) { input_.Reset(boss); previousStick_ = 0; }
	std::optional<RunProgress::Upgrade> Update(bool enabled);
	void Draw(const RunProgress& progress);
	std::optional<RunProgress::Upgrade> UpdateFromInput(const UpgradeMenuInput::Frame& frame) { return input_.Update(frame); }
private:
	UpgradeMenuInput input_;
	int previousStick_ = 0;
	std::unique_ptr<KamataEngine::Sprite> shape_;
	std::unique_ptr<KamataEngine::Sprite> label_;
	void Label(int row, float x, float y);
};
