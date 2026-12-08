#include "../Axe.h"
#include "../AxeShockwave.h"
#include "../TopDownMap.h"
#include "../BowShotEffect.h"
#include <cassert>
#include <cmath>
#include <fstream>
#include <list>
#include <memory>
#include <cstdlib>
#include <crtdbg.h>

// circle/ringの衝撃波・壁際の切り取り・弓の発射光を実エンジンで描く。
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
	using namespace KamataEngine;
	_set_error_mode(_OUT_TO_STDERR);
	_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
	_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
	_CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
	KamataEngine::Initialize(L"Axe charge smoke");
	{
		TopDownMap map;
		map.Load("Resources/maps/rooms/topdown_room.tmj");
		Camera camera;
		camera.Initialize();
		camera.translation_ = {0.0f, 7.0f, -10.0f};
		camera.rotation_ = {std::atan2(7.0f, 10.0f), 0.0f, 0.0f};
		camera.UpdateMatrix();
		std::unique_ptr<Model> sphere(Model::CreateFromOBJ("sphereEffectGrain", true));
		std::unique_ptr<Model> box(Model::CreateFromOBJ("boxEffectGrain", true));
		std::unique_ptr<Model> circle(Model::CreateFromOBJ("circle", false));
		std::unique_ptr<Model> ring(Model::CreateFromOBJ("ring", false));
		const CircleAssets circles{circle.get(), ring.get(), TextureManager::Load("circle/circle.png"), TextureManager::Load("ring/ring.png")};
		TopDownMap wallMap;
		wallMap.Load("Tests/fixtures/topdown_room_small.tmj");
		const uint32_t texture = TextureManager::Load("white1x1.png");
		std::list<AxeShockwave> waves;
		std::list<BowShotEffect> shots;
		Axe axe;
		axe.Reset();
		int impacts = 0;
		for (int frame = 0; frame < 215; ++frame)
		{
			if (KamataEngine::Update()) { return 1; }
			for (auto& wave : waves) { wave.Update(1.0f / 60.0f); }
			waves.remove_if([](const AxeShockwave& wave) { return wave.IsDead(); });
			for (auto& shot : shots) { shot.Update(1.0f / 60.0f); }
			shots.remove_if([](const BowShotEffect& shot) { return shot.IsDead(); });
			if (frame == 10 || frame == 60 || frame == 110 || frame == 170)
			{
				Bow::Shot shot;
				shot.comboStep = frame == 60 ? 2 : (frame == 110 ? 3 : 1);
				shot.finisher = frame == 110;
				shot.chargeRatio = frame == 170 ? 1.0f : 0.0f;
				shots.emplace_back(box.get(), &camera, texture, Vector3{0, 1, 0}, Vector3{0, 0, 1}, shot, circles);
			}
			const bool held = frame < 36 || (frame >= 100 && frame < 160);
			axe.Update(1.0f / 60.0f, frame == 0 || frame == 100, held);
			if (const auto impact = axe.ConsumeShockwave())
			{
				assert(impact->radius >= 2.0f && impact->radius <= 4.0f);
				waves.emplace_back(sphere.get(), box.get(), &camera, texture, impacts == 0 ? &map : &wallMap,
					Vector3{impacts == 0 ? -2.0f : 0.0f, 0.0f, 0.0f}, *impact, circles);
				++impacts;
			}
			ImGuiManager::GetInstance()->Begin();
			ImGuiManager::GetInstance()->End();
			DirectXCommon::GetInstance()->PreDraw();
			Model::PreDraw();
			for (auto& wave : waves) { wave.Draw(); }
			for (auto& shot : shots) { shot.Draw(); }
			Model::PostDraw();
			ImGuiManager::GetInstance()->Draw();
			DirectXCommon::GetInstance()->PostDraw();
		}
		assert(impacts == 2 && waves.empty() && shots.empty());
	}
	KamataEngine::Finalize();
	std::ofstream("../Generated/axe-charge-smoke-result.txt") << "PASS: 215 frames; circle/ring shockwaves, wall clipping, bow rings/twist arc, cleanup\n";
	return 0;
}
