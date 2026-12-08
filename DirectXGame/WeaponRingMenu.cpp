#include "WeaponRingMenu.h"
#include "GamePadInput.h"
#include "CircleAssets.h"

#include <cmath>
#include <numbers>

using namespace KamataEngine;

namespace {
constexpr float kCenterX = WinApp::kWindowWidth * 0.5f;
constexpr float kCenterY = WinApp::kWindowHeight * 0.5f;
constexpr float kPi = std::numbers::pi_v<float>;
}

void WeaponRingMenu::Initialize(uint32_t whiteTexture)
{
	// 円画像を左右に切り分け、中央を小さい円で覆って2区画のリングにする。
	const auto circleTexture = TextureManager::Load("circle/circle.png");
	const auto ringTexture = TextureManager::Load("ring/ring.png");
	constexpr float diameter = 328.0f / CircleAssets::kTextureRadius;
	constexpr float centerCorrection = diameter * (0.5f - CircleAssets::kCenterU);
	for (int side = 0; side < 2; ++side)
	{
		halves_[side].reset(Sprite::Create(circleTexture, {}, {1, 1, 1, 1}, {0.5f, 0.5f}));
		halves_[side]->SetTextureRect({128.0f * side, 0}, {128, 256});
		halves_[side]->SetSize({diameter * 0.5f, diameter});
		halves_[side]->SetPosition({kCenterX + (side == 0 ? -0.25f : 0.25f) * diameter + centerCorrection, kCenterY});
	}
	innerDisk_.reset(Sprite::Create(circleTexture, {}, {0.02f, 0.04f, 0.065f, 0.98f}, {0.5f, 0.5f}));
	constexpr float innerDiameter = 192.0f / CircleAssets::kTextureRadius;
	innerDisk_->SetSize({innerDiameter, innerDiameter});
	innerDisk_->SetPosition({kCenterX + innerDiameter * (0.5f - CircleAssets::kCenterU), kCenterY});
	outerRing_.reset(Sprite::Create(ringTexture, {}, {0.35f, 0.7f, 0.9f, 0.7f}, {0.5f, 0.5f}));
	constexpr float outerDiameter = 336.0f / CircleAssets::kTextureRadius;
	outerRing_->SetSize({outerDiameter, outerDiameter});
	outerRing_->SetPosition({kCenterX + outerDiameter * (0.5f - CircleAssets::kCenterU), kCenterY});
	shape_.reset(Sprite::Create(whiteTexture, {}, {1.0f, 1.0f, 1.0f, 1.0f}, {0.5f, 0.5f}));
	label_.reset(Sprite::Create(TextureManager::Load("UI/weapon-ring-labels.png"), {},
		{1.0f, 1.0f, 1.0f, 1.0f}, {0.5f, 0.5f}));
	label_->SetSize({640.0f, 40.0f});
	previousMouse_ = Input::GetInstance()->GetMousePosition();
}

bool WeaponRingMenu::Update(WeaponController& weapons, bool controlsEnabled)
{
	Input* input = Input::GetInstance();
	const Vector2 mouse = input->GetMousePosition();
	WeaponRingInput::Frame frame;
	frame.controlsEnabled = controlsEnabled && GetForegroundWindow() == WinApp::GetInstance()->GetHwnd();
	frame.keyboardPressed = input->TriggerKey(DIK_TAB);
	frame.keyboardHeld = input->PushKey(DIK_TAB);
	frame.cancelPressed = input->IsTriggerMouse(1);
	// WASD・方向キーはリング中も移動へ使うので、武器選択には1/2を割り当てる。
	frame.leftPressed = input->TriggerKey(DIK_1);
	frame.rightPressed = input->TriggerKey(DIK_2);
	frame.pointerMoved = std::abs(mouse.x - previousMouse_.x) > 0.1f || std::abs(mouse.y - previousMouse_.y) > 0.1f;
	frame.pointerX = mouse.x - kCenterX;
	frame.pointerY = mouse.y - kCenterY;
	frame.pad = GamePadInput::GetFrame();
	previousMouse_ = mouse;
	return UpdateFromInput(weapons, frame);
}

void WeaponRingMenu::DrawRectangle(float x, float y, float width, float height, float rotation, const Vector4& color)
{
	shape_->SetPosition({x, y});
	shape_->SetSize({width, height});
	shape_->SetRotation(rotation);
	shape_->SetColor(color);
	shape_->Draw();
}

void WeaponRingMenu::DrawLabel(int row, float x, float y)
{
	label_->SetPosition({x, y});
	label_->SetTextureRect({0.0f, static_cast<float>(row) * 40.0f}, {640.0f, 40.0f});
	label_->Draw();
}

void WeaponRingMenu::DrawIcon(WeaponType weapon, float x, float y, float scale)
{
	const Vector4 wood = {0.95f, 0.67f, 0.32f, 1.0f};
	const Vector4 steel = {0.82f, 0.94f, 1.0f, 1.0f};
	if (weapon == WeaponType::Bow)
	{
		// 弓の曲線と弦、矢を矩形で描く。
		for (int index = 0; index < 10; ++index)
		{
			const float angle = -kPi * 0.5f + kPi * (static_cast<float>(index) + 0.5f) / 10.0f;
			DrawRectangle(x + std::cos(angle) * 22.0f * scale, y + std::sin(angle) * 22.0f * scale,
				8.0f * scale, 4.0f * scale, angle + kPi * 0.5f, wood);
		}
		DrawRectangle(x, y, 2.0f * scale, 44.0f * scale, 0.0f, steel);
		DrawRectangle(x + 10.0f * scale, y, 47.0f * scale, 2.0f * scale, 0.0f, steel);
		DrawRectangle(x + 31.0f * scale, y - 3.0f * scale, 10.0f * scale, 2.0f * scale, kPi * 0.25f, steel);
		DrawRectangle(x + 31.0f * scale, y + 3.0f * scale, 10.0f * scale, 2.0f * scale, -kPi * 0.25f, steel);
	}
	else
	{
		DrawRectangle(x, y + 4.0f * scale, 6.0f * scale, 53.0f * scale, kPi * 0.2f, wood);
		DrawRectangle(x + 11.0f * scale, y - 12.0f * scale, 33.0f * scale, 20.0f * scale, kPi * 0.2f, steel);
		DrawRectangle(x + 24.0f * scale, y - 2.0f * scale, 8.0f * scale, 26.0f * scale, kPi * 0.2f, steel);
	}
}

void WeaponRingMenu::Draw(const WeaponController& weapons)
{
	Sprite::PreDraw();
	// 閉じている間も現在の武器と呼び出し方を表示する。Releaseでも同じUIを使う。
	DrawIcon(weapons.GetEquipped(), 305.0f, 658.0f, 0.55f);
	DrawLabel(weapons.GetEquipped() == WeaponType::Bow ? 1 : 2, 350.0f, 661.0f);
	DrawLabel(6, 280.0f, 702.0f);
	if (weapons.IsSelecting())
	{
		DrawRectangle(kCenterX, kCenterY, static_cast<float>(WinApp::kWindowWidth),
			static_cast<float>(WinApp::kWindowHeight), 0.0f, {0.015f, 0.025f, 0.045f, 0.62f});
		for (int side = 0; side < 2; ++side)
		{
			const bool selected = (side == 0 ? WeaponType::Bow : WeaponType::Axe) == weapons.GetPreview();
			halves_[side]->SetColor(selected ? Vector4{0.17f, 0.48f, 0.72f, 0.96f} : Vector4{0.10f, 0.16f, 0.23f, 0.96f});
			halves_[side]->Draw();
		}
		DrawRectangle(kCenterX, kCenterY, 4.0f, 332.0f, 0.0f, {0.02f, 0.04f, 0.065f, 0.98f});
		innerDisk_->Draw();
		outerRing_->Draw();
		DrawIcon(WeaponType::Bow, kCenterX - 132.0f, kCenterY - 12.0f, 1.0f);
		DrawIcon(WeaponType::Axe, kCenterX + 132.0f, kCenterY - 12.0f, 1.0f);
		DrawLabel(1, kCenterX - 132.0f, kCenterY + 36.0f);
		DrawLabel(2, kCenterX + 132.0f, kCenterY + 36.0f);
		DrawLabel(0, kCenterX, 152.0f);
		DrawLabel(weapons.GetPreview() == WeaponType::Bow ? 1 : 2, kCenterX, kCenterY - 10.0f);
		DrawLabel(weapons.GetPreview() == weapons.GetEquipped() ? 7 : 8, kCenterX, kCenterY + 24.0f);
		const bool gamepadMenu = ringInput_.UsesGamepad();
		DrawLabel(gamepadMenu ? 9 : 3, kCenterX, 574.0f);
		DrawLabel(gamepadMenu ? 10 : 4, kCenterX, 610.0f);
		DrawLabel(gamepadMenu ? 11 : 5, kCenterX, 644.0f);
	}
	Sprite::PostDraw();
}
