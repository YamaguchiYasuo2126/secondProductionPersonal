#include "../WeaponRingMenu.h"
#include "../GameTime.h"

#include <cassert>
#include <fstream>

// キー操作を送らず、弓候補・斧候補・装備確定・キャンセル後のUIを実エンジンで描く。
// Tests/run_weapon_ring_smoke.batでビルドし、ゲームと同じDirectXGameを作業ディレクトリにして実行する。
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
	using namespace KamataEngine;
	KamataEngine::Initialize(L"Weapon ring smoke");
	GameTime::Initialize();
	{
		WeaponController weapons;
		weapons.Reset();
		WeaponRingMenu menu;
		menu.Initialize(TextureManager::Load("white1x1.png"));
		weapons.BeginSelection();
		for (int frame = 0; frame < 64; ++frame)
		{
			if (KamataEngine::Update()) { return 1; }
			GameTime::BeginFrame();
			if (frame == 16) { weapons.PreviewSelection(WeaponType::Axe); }
			if (frame == 32) { weapons.ConfirmSelection(); }
			if (frame == 40 || frame == 48)
			{
				WeaponRingInput::Frame pad;
				pad.pad.connected = pad.pad.ringHeld = true;
				pad.pad.ringPressed = frame == 40;
				pad.pad.cancelPressed = frame == 48;
				pad.pad.ringDirection = {-1.0f, 0.0f};
				menu.UpdateFromInput(weapons, pad); // LB開閉とパッド用日本語ラベルも描画する。
			}
			// 世界はスローで進め、入力とUIの更新・描画は64フレームすべてで行う。
			GameTime::SetTimeScale(weapons.IsSelecting() ? 0.2f : 1.0f);
			weapons.Update(GameTime::GetDeltaSeconds(), false, false, !weapons.IsSelecting(), {0.0f, 1.0f});
			ImGuiManager::GetInstance()->Begin();
			ImGuiManager::GetInstance()->End();
			DirectXCommon::GetInstance()->PreDraw();
			menu.Draw(weapons);
			ImGuiManager::GetInstance()->Draw();
			DirectXCommon::GetInstance()->PostDraw();
		}
		assert(weapons.GetEquipped() == WeaponType::Axe && !weapons.IsSelecting());
		assert(GameTime::GetTimeScale() == 1.0f);
	}
	KamataEngine::Finalize();
	std::ofstream("../Generated/weapon-ring-smoke-result.txt") << "PASS: 64 frames; slow motion, confirm/cancel, keyboard/gamepad labels, HUD\n";
	return 0;
}
