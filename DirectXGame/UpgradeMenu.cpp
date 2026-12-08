#include "UpgradeMenu.h"
#include "GamePadInput.h"

using namespace KamataEngine;

void UpgradeMenu::Initialize(uint32_t whiteTexture)
{
	shape_.reset(Sprite::Create(whiteTexture, {}, {1, 1, 1, 1}, {0.5f, 0.5f}));
	label_.reset(Sprite::Create(TextureManager::Load("UI/upgrade-menu.png"), {}, {1, 1, 1, 1}, {0.5f, 0.5f}));
	label_->SetSize({640, 40});
}

std::optional<RunProgress::Upgrade> UpgradeMenu::Update(bool enabled)
{
	auto* keys = Input::GetInstance();
	const auto& pad = GamePadInput::GetFrame();
	const float axis = pad.movement.x;
	const int stick = axis > 0.55f ? 1 : axis < -0.55f ? -1 : 0;
	UpgradeMenuInput::Frame frame;
	frame.enabled = enabled;
	frame.confirmHeld = keys->PushKey(DIK_RETURN) || keys->PushKey(DIK_SPACE) || pad.confirmHeld || pad.attackHeld;
	frame.confirmPressed = keys->TriggerKey(DIK_RETURN) || keys->TriggerKey(DIK_SPACE) || pad.confirmPressed;
	frame.horizontal = keys->TriggerKey(DIK_RIGHT) || keys->TriggerKey(DIK_D) ? 1
		: keys->TriggerKey(DIK_LEFT) || keys->TriggerKey(DIK_A) ? -1 : stick != previousStick_ ? stick : 0;
	if (keys->TriggerKey(DIK_1)) { frame.directChoice = 0; }
	if (keys->TriggerKey(DIK_2)) { frame.directChoice = 1; }
	if (keys->TriggerKey(DIK_3)) { frame.directChoice = 2; }
	previousStick_ = stick;
	return input_.Update(frame);
}

void UpgradeMenu::Label(int row, float x, float y)
{
	label_->SetPosition({x, y});
	label_->SetTextureRect({0, static_cast<float>(row) * 40.0f}, {640, 40});
	label_->Draw();
}

void UpgradeMenu::Draw(const RunProgress& progress)
{
	if (!progress.IsChoosing()) { return; }
	Sprite::PreDraw();
	shape_->SetPosition({640, 360});
	shape_->SetSize({1280, 720});
	shape_->SetColor({0.015f, 0.025f, 0.05f, 0.94f});
	shape_->Draw();
	Label(progress.IsBossReward() ? 1 : 0, 640, 160);
	Label(2, 640, 205);
	for (int index = 0; index < 3; ++index)
	{
		const float x = 300.0f + static_cast<float>(index) * 340.0f;
		const bool selected = input_.GetSelected() == index;
		shape_->SetPosition({x, 370});
		shape_->SetSize({310, 230});
		shape_->SetColor(selected ? Vector4{0.7f, 0.49f, 0.12f, 1} : Vector4{0.12f, 0.18f, 0.26f, 1});
		shape_->Draw();
		shape_->SetSize({302, 222});
		shape_->SetColor({0.035f, 0.065f, 0.11f, 1});
		shape_->Draw();
		Label(3 + index + (progress.IsBossReward() ? 3 : 0), x, 300);
		Label(9 + index + (progress.IsBossReward() ? 3 : 0), x, 356);
		Label(15 + index + (progress.IsBossReward() ? 3 : 0), x, 402);
		if (!progress.CanChoose(RunProgress::Choice(index, progress.IsBossReward()))) { Label(24, x, 454); }
		else if (selected) { Label(21, x, 454); }
	}
	Label(22, 640, 548);
	Label(23, 640, 590);
	Sprite::PostDraw();
}
