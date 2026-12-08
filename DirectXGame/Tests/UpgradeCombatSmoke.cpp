#include "../Arrow.h"
#include "../AxeSlash.h"
#include "../AxeShockwaveState.h"
#include "../WalkEnemy.h"
#include "../Player.h"
#include "../TopDownMap.h"
#include "../UpgradeMenu.h"
#include "../GameTime.h"
#include "../RushAimScreenEffect.h"
#include "../MyMathUtility.h"
#include <d3d12sdklayers.h>
#include <cassert>
#include <cmath>
#include <fstream>
#include <memory>
#include <list>
#include <cstdlib>
#include <crtdbg.h>
#include <iostream>

// 実モデルで跳弾・斬撃・見切り・両報酬UIを検証する。実機入力や画面操作は使わない。
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
	using namespace KamataEngine;
	_set_error_mode(_OUT_TO_STDERR);
	_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
	_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
	_CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
	KamataEngine::Initialize(L"Upgrade combat smoke");
	GameTime::Initialize();
	{
		TopDownMap map, wallMap;
		map.Load("Resources/maps/rooms/topdown_room.tmj");
		wallMap.Load("Tests/fixtures/topdown_room_small.tmj");
		Camera camera; camera.Initialize();
		camera.translation_ = {0, 20, -15};
		camera.rotation_ = {std::atan2(20.0f, 15.0f), 0, 0}; camera.UpdateMatrix();
		std::unique_ptr<Model> playerModel(Model::CreateFromOBJ("player", true));
		std::unique_ptr<Model> enemyModel(Model::CreateFromOBJ("enemy", true));
		std::unique_ptr<Model> box(Model::CreateFromOBJ("boxEffectGrain", true));
		std::unique_ptr<Model> bow(Model::CreateFromOBJ("bow", false));
		std::unique_ptr<Model> axeModel(Model::CreateFromOBJ("axe", false));
		std::unique_ptr<Model> arrowModel(Model::CreateFromOBJ("arrow", false));
		std::unique_ptr<Model> circle(Model::CreateFromOBJ("circle", false));
		std::unique_ptr<Model> ring(Model::CreateFromOBJ("ring", false));
		const CircleAssets circles{circle.get(), ring.get(), TextureManager::Load("circle/circle.png"), TextureManager::Load("ring/ring.png")};
		const auto white = TextureManager::Load("white1x1.png");
		RushAimScreenEffect screen;
		assert(screen.Initialize() && !screen.IsVisible()); // 実際にVS/PSをコンパイルしてPSOを作る。
		std::unique_ptr<Sprite> hud(Sprite::Create(white, {40, 40}));
		hud->SetSize({160, 12}); hud->SetColor({0.2f, 0.9f, 0.4f, 1});
		Microsoft::WRL::ComPtr<ID3D12InfoQueue> debugMessages;
		DirectXCommon::GetInstance()->GetDevice()->QueryInterface(IID_PPV_ARGS(debugMessages.GetAddressOf()));
		if (debugMessages) { debugMessages->ClearStoredMessages(); }
		Player player;
		player.Initialize(playerModel.get(), &camera, &map, {0, 0.4f, 0}, bow.get(), axeModel.get());
		const auto enemyAt = [&](const TopDownMap& terrain, Vector3 position)
		{
			assert(!terrain.IsSolidAt(position.x, position.z));
			auto enemy = std::make_unique<WalkEnemy>();
			enemy->InitializeWalkEnemy(enemyModel.get(), box.get(), &camera, &terrain, &player, position, white, 1000, circles);
			return enemy;
		};
		const auto draw = [&](auto&& models, auto&& sprites)
		{
			assert(!KamataEngine::Update());
			ImGuiManager::GetInstance()->Begin(); ImGuiManager::GetInstance()->End();
			DirectXCommon::GetInstance()->PreDraw();
			Model::PreDraw(); models(); Model::PostDraw();
			screen.Draw();
			sprites();
			ImGuiManager::GetInstance()->Draw(); DirectXCommon::GetInstance()->PostDraw();
			if (debugMessages)
			{
				for (UINT64 index = 0; index < debugMessages->GetNumStoredMessages(); ++index)
				{
					SIZE_T bytes = 0; debugMessages->GetMessage(index, nullptr, &bytes);
					std::vector<char> storage(bytes);
					auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data());
					assert(SUCCEEDED(debugMessages->GetMessage(index, message, &bytes)));
					if (message->Severity <= D3D12_MESSAGE_SEVERITY_ERROR)
					{
						std::cerr << message->pDescription << '\n'; assert(false);
					}
				}
				debugMessages->ClearStoredMessages();
			}
		};
		{
			assert(!axeModel->GetMeshes().empty());
			for (const auto& mesh : axeModel->GetMeshes())
			{
				assert(mesh->GetMaterial()->textureFilename_.find("axe.png") != std::string::npos);
			}
			const auto equipAxe = [](Player& actor)
			{
				auto& weapons = actor.GetWeapons();
				weapons.BeginSelection(); weapons.PreviewSelection(WeaponType::Axe); weapons.ConfirmSelection();
				weapons.Update(0, false, false, true, {0, 1});
			};
			const auto checkPose = [&](Player& actor)
			{
				actor.UpdateEquipmentVisuals();
				const auto& transform = actor.GetAxeWorldTransform();
				const auto grip = MyMathUtility::Transform({0, -0.497815f, 0}, transform.matWorld_);
				const auto& origin = actor.GetWorldTransform().translation_;
				assert(std::abs(grip.x - origin.x - std::sin(transform.rotation_.y) * 0.1f) < 0.0001f);
				assert(std::abs(grip.y - origin.y - 0.3f) < 0.0001f);
				assert(std::abs(grip.z - origin.z - std::cos(transform.rotation_.y) * 0.1f) < 0.0001f);
				assert(transform.scale_.x == 0.45f && transform.scale_.y == 0.45f && transform.scale_.z == 0.45f);
				float lowest = 999;
				for (const auto& mesh : axeModel->GetMeshes())
				{
					for (const auto& vertex : mesh->GetVertices())
					{
						const auto world = MyMathUtility::Transform(vertex.pos, transform.matWorld_);
						assert(std::isfinite(world.x) && std::isfinite(world.y) && std::isfinite(world.z));
						lowest = (std::min)(lowest, world.y);
					}
				}
				assert(lowest >= -0.001f); // 刃と柄が床へ埋まらないことを全頂点で確認する。
				return lowest;
			};
			equipAxe(player);
			auto& weapons = player.GetWeapons();
			for (int step = 1; step <= 3; ++step)
			{
				weapons.Update(0.02f, true, true, true, {0, 1});
				weapons.Update(0, false, false, true, {0, 1});
				assert(weapons.GetAxe().GetAttackComboStep() == step);
				for (int frame = 0; frame < 60 && weapons.GetAxe().IsAttacking(); ++frame)
				{
					checkPose(player);
					draw([&] { player.Draw(); }, [] {});
					weapons.Update(1.0f / 60, false, false, true, {0, 1});
				}
				assert(!weapons.GetAxe().IsAttacking());
			}
			for (float held : {0.65f, 1.0f})
			{
				weapons.Update(held, true, true, true, {0, 1});
				checkPose(player);
				assert(player.GetAxeWorldTransform().rotation_.x < 0.1f); // 刃を頭上へ上げた姿勢。
				draw([&] { player.Draw(); }, [] {});
				weapons.Update(0, false, false, true, {0, 1});
				bool landingSeen = false;
				for (int frame = 0; frame < 80 && weapons.GetAxe().IsAttacking(); ++frame)
				{
					const float lowest = checkPose(player);
					const float elapsed = weapons.GetAxe().GetElapsed();
					if (elapsed >= Axe::kChargedWindup && elapsed < Axe::kChargedWindup + Axe::kActive)
					{
						assert(lowest < 0.12f); landingSeen = true;
					}
					draw([&] { player.Draw(); }, [] {});
					weapons.Update(1.0f / 60, false, false, true, {0, 1});
				}
				assert(landingSeen && !weapons.GetAxe().IsAttacking());
			}
			// 攻撃範囲の調整や強化がモデルの急な拡大につながらない。
			auto settings = weapons.GetAxe().GetSettings(); settings.range = 4;
			weapons.SetAxeSettings(settings);
			WeaponModifiers modifiers; modifiers.axeArea = 2;
			player.SetUpgradeModifiers(modifiers); checkPose(player);
			weapons.SetAxeSettings(Axe::Settings{});
			player.ResetForRun({0, 0.4f, 0});
			for (int direction = 0; direction < 8; ++direction)
			{
				Player oriented;
				oriented.Initialize(playerModel.get(), &camera, &map, {0, 0.4f, 0}, bow.get(), axeModel.get());
				equipAxe(oriented);
				const float angle = direction * 3.14159265f / 4;
				assert(oriented.TryDodge(std::sin(angle), std::cos(angle)));
				oriented.Update(false, false); checkPose(oriented);
				draw([&] { oriented.Draw(); }, [] {});
			}
		}
		{
			auto first = enemyAt(map, {0, 0.4f, 3});
			auto second = enemyAt(map, {3, 0.4f, 3});
			const std::array<BaseEnemy*, 2> targets{first.get(), second.get()};
			Bow::Shot shot; shot.damage = 10; shot.ricochets = 1;
			Arrow arrow(arrowModel.get(), &camera, &map, {0, 0.6f, 0}, {0, 0, 1}, shot);
			assert(!arrow.Update(0.05f, targets));
			draw([&] { arrow.Draw(); first->Draw(); second->Draw(); }, [] {});
			const auto hit = arrow.Update(0.05f, targets);
			assert(hit && hit->enemy == first.get() && hit->damage == 10 && arrow.IsAlive());
			assert(first->TakeHit(hit->damage));
			draw([&] { arrow.Draw(); first->Draw(); second->Draw(); }, [] {});
			const auto bounce = arrow.Update(0.2f, targets);
			assert(bounce && bounce->enemy == second.get() && std::abs(bounce->damage - 6.5f) < 0.001f && !arrow.IsAlive());
			// 同じ標的へ戻らず、残り射程でも制限される。
			Arrow shortArrow(arrowModel.get(), &camera, &map, {0, 0.6f, 0}, {0, 0, 1}, [&] { auto s = shot; s.range = 3; return s; }());
			assert(shortArrow.Update(0.2f, targets) && !shortArrow.IsAlive());
		}
		{
			auto first = enemyAt(wallMap, {-1, 0.4f, 0});
			auto behindWall = enemyAt(wallMap, {-6.5f, 0.4f, 0});
			const std::array<BaseEnemy*, 2> targets{first.get(), behindWall.get()};
			Bow::Shot shot; shot.damage = 10; shot.ricochets = 1;
			Arrow arrow(arrowModel.get(), &camera, &wallMap, {-1, 0.6f, -3}, {0, 0, 1}, shot);
			const auto hit = arrow.Update(0.2f, targets);
			assert(hit && hit->enemy == first.get() && !arrow.IsAlive());
			Axe::SlashAttack attack{1, 30, 12, std::make_shared<std::unordered_set<uint64_t>>()};
			AxeSlash slash(circles, &camera, &wallMap, {-1, 0, 0}, {-1, 0, 0}, attack);
			const std::array<BaseEnemy*, 1> blocked{behindWall.get()};
			assert(slash.Update(0.5f, blocked).empty() && !slash.IsAlive());
		}
		{
			std::vector<std::unique_ptr<WalkEnemy>> enemies;
			for (Vector3 position : {Vector3{0, 0.4f, 6}, Vector3{6, 0.4f, 0}, Vector3{0, 0.4f, -6}, Vector3{-6, 0.4f, 0}, Vector3{0, 0.4f, 2}})
			{
				enemies.push_back(enemyAt(map, position));
			}
			std::vector<BaseEnemy*> targets;
			for (auto& enemy : enemies) { targets.push_back(enemy.get()); }
			Axe::SlashAttack attack{4, 58.5f, 12, std::make_shared<std::unordered_set<uint64_t>>(), 4};
			std::list<AxeSlash> slashes;
			for (Vector3 direction : {Vector3{0, 0, 1}, Vector3{1, 0, 0}, Vector3{0, 0, -1}, Vector3{-1, 0, 0}})
			{
				slashes.emplace_back(circles, &camera, &map, Vector3{0, 0, 0}, direction, attack);
			}
			int hits = 0;
			for (int frame = 0; frame < 24; ++frame)
			{
				for (auto& slash : slashes)
				{
					for (auto& hit : slash.Update(0.05f, targets)) { assert(hit.enemy->TakeHit(hit.damage)); ++hits; }
				}
				slashes.remove_if([](const AxeSlash& slash) { return !slash.IsAlive(); });
				draw([&] { for (auto& slash : slashes) { slash.Draw(); } for (auto& enemy : enemies) { enemy->Draw(); } }, [] {});
			}
			assert(hits == 4 && slashes.empty() && enemies.back()->GetHp() == 1000);
			// 同じ一振りから出た4発が中心で重なっても、近接・衝撃波を含めて1回。
			auto center = enemyAt(map, {0, 0.4f, 0});
			attack.hits = std::make_shared<std::unordered_set<uint64_t>>(); attack.innerRadius = 0;
			const std::array<BaseEnemy*, 1> target{center.get()};
			int duplicates = 0;
			for (int index = 0; index < 4; ++index)
			{
				AxeSlash slash(circles, &camera, &map, {0, 0, 0}, {0, 0, 1}, attack);
				duplicates += static_cast<int>(slash.Update(0, target).size());
			}
			assert(duplicates == 1);
			AxeShockwaveState wave({1, 90, 4, attack.hits});
			assert(!wave.RegisterHit(center->GetId()));
		}
		{
			WeaponModifiers modifiers; modifiers.insight = true;
			player.SetUpgradeModifiers(modifiers);
			auto melee = enemyAt(map, {0, 0.4f, 1});
			melee->Update(0.4f); melee->Update(0.5f); // 実際の予告付き近接攻撃の判定を発生させる。
			assert(player.TryDodge(0, 1));
			assert(!melee->TryAttackPlayer(player) && player.GetHp() == 100 && player.GetInsight().IsActive());
			assert(player.GetInsight().EnemyScale(1) == 0.3f && player.GetInsight().EnemyScale(0.2f) == 0.2f);
			GameTime::SetTimeScale(0.2f); // リング倍率でも画面演出は実時間で進む。
			int visibleFrames = 0, fadingFrames = 0;
			for (int frame = 0; frame < 60; ++frame)
			{
				player.Update(false, false);
				screen.Update(player.GetInsight().IsActive(), GameTime::GetUnscaledDeltaSeconds(), {0.48f, 0.52f});
				if (screen.IsVisible()) { ++visibleFrames; if (!player.GetInsight().IsActive()) { ++fadingFrames; } }
				if (frame == 10) { assert(screen.GetStrength() == 1 && screen.GetElapsedSeconds() > 0.17f); }
				if (frame == 35) { assert(player.GetInsight().IsActive() && screen.GetStrength() == 1); }
				draw([&] { player.Draw(); melee->Draw(); }, [&] { Sprite::PreDraw(); hud->Draw(); Sprite::PostDraw(); });
			}
			assert(visibleFrames >= 48 && fadingFrames >= 4 && !screen.IsVisible() && screen.GetElapsedSeconds() == 0);
			GameTime::SetTimeScale(1);
			screen.Update(true, 0.05f, {0.6f, 0.45f});
			assert(screen.IsVisible() && screen.GetElapsedSeconds() <= 0.051f); // 次の成功で波を再スタート。
			screen.Reset(); assert(!screen.IsVisible() && screen.GetElapsedSeconds() == 0);
			player.ResetForRun({0, 0.4f, 0});
			assert(!player.GetInsight().IsActive() && player.GetInsight().Cooldown() == 0);
			assert(player.TryDodge(0, 1) && !player.TakeDamage(8) && !player.GetInsight().IsActive());
		}
		UpgradeMenu menu; menu.Initialize(white);
		for (bool boss : {false, true})
		{
			for (int choice = 0; choice < 3; ++choice)
			{
				RunProgress progress; progress.OpenReward(boss); menu.Open(boss);
				UpgradeMenuInput::Frame input; input.directChoice = choice;
				assert(!menu.UpdateFromInput(input));
				draw([] {}, [&] { menu.Draw(progress); });
				input.confirmHeld = input.confirmPressed = true;
				const auto selected = menu.UpdateFromInput(input);
				assert(selected == RunProgress::Choice(choice, boss) && progress.Choose(*selected));
			}
		}
	}
	KamataEngine::Finalize();
	std::ofstream("../Generated/upgrade-combat-smoke-result.txt") << "PASS: authored axe texture/grip/three-hit combo/partial-full slam/floor/8 directions/fixed scale; ricochet/slashes; insight shader/fade/reset; HUD; reward cards\n";
	return 0;
}
