#include "../EnemyManager.h"
#include "../PhaseController.h"
#include "../Player.h"
#include "../TopDownMap.h"
#include "../BossEnemy.h"
#include "../RunProgress.h"
#include "../UpgradeMenu.h"
#include "../Arrow.h"
#include "../GameTime.h"
#include "../TitleScene.h"
#include "../ClearScene.h"
#include "../WalkEnemy.h"
#include "../MeleeCollision.h"
#include "../RangedEnemy.h"
#include "../EnemyProjectile.h"
#include <cassert>
#include <cmath>
#include <fstream>
#include <memory>
#include <set>
#include <list>
#include <cstdlib>
#include <crtdbg.h>

// 実モデルで通常戦→報酬→ボスの2攻撃→矢による撃破→ボス報酬まで検証する。
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
	// コマンド検証ではassertダイアログで止めず、原因を標準エラーへ出して終了する。
	_set_error_mode(_OUT_TO_STDERR);
	_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
	_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
	_CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
	using namespace KamataEngine;
	KamataEngine::Initialize(L"Phase flow smoke");
	GameTime::Initialize();
	GameTime::SetTimeScale(6.0f); // 固定1/60秒を0.1秒として、プレイヤーの無敵時間も同じ速さで進める。
	{
		TopDownMap map;
		map.Load("Resources/maps/rooms/topdown_room.tmj");
		Camera camera;
		camera.Initialize();
		camera.translation_ = {0.0f, 20.0f, -15.0f};
		camera.rotation_ = {std::atan2(20.0f, 15.0f), 0.0f, 0.0f};
		camera.UpdateMatrix();
		std::unique_ptr<Model> playerModel(Model::CreateFromOBJ("player", true));
		std::unique_ptr<Model> walkModel(Model::CreateFromOBJ("enemy", true));
		std::unique_ptr<Model> box(Model::CreateFromOBJ("boxEffectGrain", true));
		std::unique_ptr<Model> sphere(Model::CreateFromOBJ("sphereEffectGrain", true));
		std::unique_ptr<Model> bowModel(Model::CreateFromOBJ("bow", false));
		std::unique_ptr<Model> arrowModel(Model::CreateFromOBJ("arrow", false));
		std::unique_ptr<Model> axeModel(Model::CreateFromOBJ("axe", false));
		assert(!bowModel->GetMeshes().empty() && !arrowModel->GetMeshes().empty());
		std::unique_ptr<Model> circle(Model::CreateFromOBJ("circle", false));
		std::unique_ptr<Model> ring(Model::CreateFromOBJ("ring", false));
		assert(!circle->GetMeshes().empty() && !ring->GetMeshes().empty());
		const CircleAssets circles{circle.get(), ring.get(), TextureManager::Load("circle/circle.png"), TextureManager::Load("ring/ring.png")};
		const uint32_t texture = TextureManager::Load("white1x1.png");
		// 実ゲームのHUD画像がロードできることも確認する。
		std::unique_ptr<Sprite> label(Sprite::Create(TextureManager::Load("UI/phase-hud.png"), {320.0f, 20.0f}));
		label->SetTextureRect({0, 280}, {640, 40});
		label->SetSize({640, 40});
		Player player;
		player.Initialize(playerModel.get(), &camera, &map, {map.SpawnX(), 0.4f, map.SpawnZ()}, bowModel.get(), axeModel.get());
		std::list<Arrow> displayArrows; // 8方向・通常/チャージ/フィニッシュの実モデルを描画する。
		EnemyManager enemies;
		enemies.Initialize(walkModel.get(), &camera, &map, &player, box.get(), texture, sphere.get(), circles);
		RunProgress progress;
		UpgradeMenu menu;
		menu.Initialize(texture);
		PhaseController phases;
		phases.Reset();
		std::set<uint64_t> spawned;
		std::size_t lastPhase = 0;
		int transitions = 0, bossDamageEvents = 0;
		bool slamSeen = false, rushSeen = false, bossKilledByArrow = false;
		for (int frame = 0; frame < 500 && phases.GetState() != PhaseController::State::Complete; ++frame)
		{
			if (KamataEngine::Update()) { return 1; }
			player.Update(false, false);
			if (frame % 10 == 0)
			{
				const float angle = static_cast<float>((frame / 10) % 8) * 3.14159265f / 4.0f;
				Bow::Shot shot;
				shot.range = 8;
				shot.visualScale = frame % 30 == 0 ? 0.4f : 0.25f;
				shot.chargeRatio = frame % 30 == 0 ? 1.0f : 0.0f;
				shot.finisher = frame % 30 == 10;
				displayArrows.emplace_back(arrowModel.get(), &camera, &map,
					player.GetWorldTransform().translation_, Vector3{std::sin(angle), 0, std::cos(angle)}, shot, sphere.get());
			}
			for (auto& arrow : displayArrows) { arrow.Update(0.1f, {}); }
			displayArrows.remove_if([](const Arrow& arrow) { return !arrow.IsAlive(); });
			enemies.Update(0.1f);
			// 1回更新して前進を確認したあと、武器が与えるダメージと同じ窓口で撃破する。
			for (const auto& enemy : enemies.GetEnemies())
			{
				if (enemy->GetHp() <= 0.0f) { continue; }
				if (enemy->IsBoss())
				{
					const auto& behavior = static_cast<const BossEnemy&>(*enemy).GetBehavior();
					if (behavior.IsActiveThisFrame())
					{
						if (behavior.IsRush()) { rushSeen = true; }
						else { slamSeen = true; }
					}
					if (enemies.ResolvePlayerAttacks(player, 0.1f)) { ++bossDamageEvents; }
					if (slamSeen && rushSeen && bossDamageEvents >= 2)
					{
						const auto& from = player.GetWorldTransform().translation_;
						const auto& to = enemy->GetWorldTransform().translation_;
						const float length = std::hypot(to.x - from.x, to.z - from.z);
						Bow::Shot shot;
						shot.damage = enemy->GetHp();
						Arrow arrow(arrowModel.get(), &camera, &map, from, {(to.x - from.x) / length, 0, (to.z - from.z) / length}, shot, sphere.get());
						const auto targets = enemies.GetTargets();
						const auto hit = arrow.Update(0.25f, targets);
						assert(hit && hit->enemy == enemy.get() && hit->type == Arrow::HitType::Enemy);
						assert(hit->enemy->TakeHit(hit->damage));
						bossKilledByArrow = true;
						assert(!enemy->TryAttackPlayer(player)); // 死亡したフレームの攻撃も停止。
					}
					continue;
				}
				const auto& before = enemy->GetPreviousPosition();
				const auto& after = enemy->GetWorldTransform().translation_;
				const auto& origin = player.GetWorldTransform().translation_;
				const float oldDistance = std::hypot(before.x - origin.x, before.z - origin.z);
				const float newDistance = std::hypot(after.x - origin.x, after.z - origin.z);
				assert(newDistance < oldDistance || dynamic_cast<RangedEnemy*>(enemy.get()));
				assert(enemy->TakeHit(enemy->GetHp()));
			}
			phases.Update(0.1f, enemies.GetAliveCount());
			if (phases.GetPhaseIndex() != lastPhase) { lastPhase = phases.GetPhaseIndex(); ++transitions; }
			if (const auto request = phases.GetSpawnRequest())
			{
				assert(enemies.TrySpawn(*request, 50.0f));
				phases.NotifySpawned();
				assert(enemies.GetAliveCount() == 1);
				const auto targets = enemies.GetTargets();
				assert(targets.size() == 1);
				assert(spawned.insert(targets.front()->GetId()).second);
				const auto& position = targets.front()->GetWorldTransform().translation_;
				assert(!map.CollidesWithSolid(position.x, position.z, 0.4f));
				assert(!map.SegmentHitsSolid(map.SpawnX(), map.SpawnZ(), position.x, position.z));
			}
			if (phases.IsRewardReady())
			{
				progress.OpenReward(phases.IsBossPhase());
				menu.Open(phases.IsBossPhase());
				UpgradeMenuInput::Frame input;
				input.directChoice = static_cast<int>(phases.GetPhaseIndex());
				assert(!menu.UpdateFromInput(input));
				input.confirmPressed = input.confirmHeld = true;
				const auto choice = menu.UpdateFromInput(input);
				assert(choice);
				// 全3カードの表示も実際のSprite描画区間で確認する（以下の描画の間は開いたまま）。
			}
			ImGuiManager::GetInstance()->Begin();
			ImGuiManager::GetInstance()->End();
			DirectXCommon::GetInstance()->PreDraw();
			Model::PreDraw();
			enemies.Draw();
			player.Draw();
			for (const auto& arrow : displayArrows) { arrow.Draw(); }
			Model::PostDraw();
			Sprite::PreDraw();
			label->Draw();
			Sprite::PostDraw();
			menu.Draw(progress);
			ImGuiManager::GetInstance()->Draw();
			DirectXCommon::GetInstance()->PostDraw();
			if (progress.IsChoosing())
			{
				assert(progress.Choose(RunProgress::Choice(static_cast<int>(phases.GetPhaseIndex()), phases.IsBossPhase())));
				player.SetUpgradeModifiers(progress.GetModifiers());
				player.Heal(phases.IsBossPhase() ? 100.0f : 30.0f);
				assert(phases.CompleteReward());
			}
		}
		assert(phases.GetState() == PhaseController::State::Complete && spawned.size() == 22 && transitions == 3);
		assert(slamSeen && rushSeen && bossKilledByArrow && progress.GetRewardCount() == 3 && player.GetHp() == 100);
		assert(progress.GetModifiers().comboRecovery == 0.85f && progress.GetModifiers().extraArrows == 1 && progress.GetModifiers().insight);
		// 削除可能になるまで更新してから、所有オブジェクトがすべて解放されることを確認する。
		for (int frame = 0; frame < 20; ++frame) { enemies.Update(0.1f); }
		assert(enemies.GetEnemies().empty());
		phases.Reset();
		assert(phases.GetPhaseIndex() == 0 && phases.GetRemainingSpawnCount() == 3);
		{
			// 小さい固定地形で、通常敵の予告・方向固定・壁遮断・死亡キャンセルを検証する。
			TopDownMap testMap;
			testMap.Load("Tests/fixtures/topdown_room_small.tmj");
			Player target;
			target.Initialize(playerModel.get(), &camera, &testMap, {0, 0.4f, 1}, bowModel.get(), axeModel.get());
			const auto createEnemy = [&](const Vector3& position)
			{
				auto enemy = std::make_unique<WalkEnemy>();
				enemy->InitializeWalkEnemy(walkModel.get(), box.get(), &camera, &testMap, &target, position, texture, 50, circles);
				enemy->SetAlwaysChase(true);
				return enemy;
			};
			const auto drawFrame = [&](WalkEnemy& enemy)
			{
				assert(!KamataEngine::Update());
				target.Update(false, false);
				ImGuiManager::GetInstance()->Begin();
				ImGuiManager::GetInstance()->End();
				DirectXCommon::GetInstance()->PreDraw();
				Model::PreDraw();
				enemy.Draw();
				target.Draw();
				Model::PostDraw();
				ImGuiManager::GetInstance()->Draw();
				DirectXCommon::GetInstance()->PostDraw();
			};
			const auto beginWarning = [&](WalkEnemy& enemy)
			{
				for (int frame = 0; frame < 20; ++frame)
				{
					enemy.Update(0.1f);
					assert(!enemy.TryAttackPlayer(target));
					drawFrame(enemy);
					if (enemy.GetAttack().GetState() == WalkEnemyAttack::State::Windup) { return; }
				}
				assert(false && "Walk enemy never started warning");
			};
			const auto advanceToHit = [&](WalkEnemy& enemy)
			{
				for (int frame = 0; frame < 10; ++frame)
				{
					enemy.Update(0.1f);
					drawFrame(enemy);
					if (enemy.GetAttack().IsActiveThisFrame()) { return; }
					assert(!enemy.TryAttackPlayer(target));
				}
				assert(false && "Walk enemy never reached active window");
			};
			{
				auto enemy = createEnemy({0, 0.4f, 0});
				beginWarning(*enemy);
				assert(target.GetHp() == 100);
				advanceToHit(*enemy);
				assert(enemy->TryAttackPlayer(target) && target.GetHp() == 92);
				target.ResetForRun({0, 0.4f, 1}); // 被弾無敵を消しても同じ一振りの再命中はしない。
				assert(!enemy->TryAttackPlayer(target) && target.GetHp() == 100);
			}
			for (const Vector3 escape : {Vector3{0, 0.4f, -1}, Vector3{0, 0.4f, 3}})
			{
				target.ResetForRun({0, 0.4f, 1});
				auto enemy = createEnemy({0, 0.4f, 0});
				beginWarning(*enemy);
				const float lockedYaw = enemy->GetWorldTransform().rotation_.y;
				target.ResetForRun(escape);
				advanceToHit(*enemy);
				assert(enemy->GetWorldTransform().rotation_.y == lockedYaw);
				assert(!enemy->TryAttackPlayer(target) && target.GetHp() == 100);
			}
			{
				target.ResetForRun({-1.5f, 0.4f, 2.5f});
				auto enemy = createEnemy({-1.5f, 0.4f, 1.5f});
				beginWarning(*enemy);
				target.ResetForRun({-2.7f, 0.4f, 2.5f});
				advanceToHit(*enemy);
				const auto& source = enemy->GetWorldTransform().translation_;
				assert(testMap.SegmentHitsSolid(source.x, source.z, -2.7f, 2.5f));
				assert(MeleeCollision::SectorHitsCircle(-2.7f - source.x, 2.5f - source.z, 0, 1,
					WalkEnemyAttack::kRange, WalkEnemyAttack::kHalfAngle, TopDownMap::kPlayerRadius));
				assert(!enemy->TryAttackPlayer(target) && target.GetHp() == 100);
			}
			{
				target.ResetForRun({0, 0.4f, 1});
				auto enemy = createEnemy({0, 0.4f, 0});
				beginWarning(*enemy);
				assert(enemy->TakeHit(enemy->GetHp()));
				enemy->Update(0.6f);
				assert(!enemy->TryAttackPlayer(target) && target.GetHp() == 100);
				drawFrame(*enemy);
			}
		}
		{
			TopDownMap testMap;
			testMap.Load("Tests/fixtures/topdown_room_small.tmj");
			Player target;
			target.Initialize(playerModel.get(), &camera, &testMap, {0, 0.4f, 6}, bowModel.get(), axeModel.get());
			const auto createRanged = [&](const Vector3& position)
			{
				auto enemy = std::make_unique<RangedEnemy>();
				enemy->InitializeRangedEnemy(walkModel.get(), box.get(), &camera, &testMap, &target, position, texture, 35);
				return enemy;
			};
			const auto draw = [&](const RangedEnemy* enemy, const EnemyProjectile* projectile, const EnemyManager* manager)
			{
				assert(!KamataEngine::Update());
				target.Update(false, false);
				ImGuiManager::GetInstance()->Begin();
				ImGuiManager::GetInstance()->End();
				DirectXCommon::GetInstance()->PreDraw();
				Model::PreDraw();
				target.Draw();
				if (enemy) { enemy->Draw(); }
				if (projectile) { projectile->Draw(); }
				if (manager) { manager->Draw(); }
				Model::PostDraw();
				ImGuiManager::GetInstance()->Draw();
				DirectXCommon::GetInstance()->PostDraw();
			};
			const auto beginAim = [&](RangedEnemy& enemy)
			{
				for (int frame = 0; frame < 20; ++frame)
				{
					enemy.Update(0.1f);
					draw(&enemy, nullptr, nullptr);
					assert(!enemy.ConsumeShot());
					if (enemy.GetAttack().GetState() == RangedEnemyAttack::State::Aim) { return; }
				}
				assert(false && "Ranged enemy did not aim");
			};
			const auto advanceFire = [&](RangedEnemy& enemy)
			{
				for (int frame = 0; frame < 10; ++frame)
				{
					enemy.Update(0.1f);
					draw(&enemy, nullptr, nullptr);
					if (enemy.GetAttack().JustFired()) { return; }
					assert(!enemy.ConsumeShot());
				}
				assert(false && "Ranged enemy did not fire");
			};
			{
				auto enemy = createRanged({0, 0.4f, 0});
				beginAim(*enemy);
				const float yaw = enemy->GetWorldTransform().rotation_.y;
				target.ResetForRun({4, 0.4f, 4});
				advanceFire(*enemy);
				assert(enemy->GetWorldTransform().rotation_.y == yaw);
				const auto shot = enemy->ConsumeShot();
				assert(shot && !enemy->ConsumeShot() && std::abs(shot->direction.x) < 0.001f && shot->direction.z > 0.99f);
				target.ResetForRun({0, 0.4f, 6});
				EnemyProjectile projectile(sphere.get(), &camera, &testMap, texture, *shot);
				bool hit = false;
				for (int frame = 0; frame < 20 && projectile.IsAlive(); ++frame)
				{
					if (const auto damage = projectile.Update(0.1f, target.GetPreviousPosition(), target.GetWorldTransform().translation_))
					{
						assert(*damage == 6 && target.TakeDamage(*damage));
						hit = true;
					}
					draw(enemy.get(), &projectile, nullptr);
				}
				assert(hit && target.GetHp() == 94 && !projectile.IsAlive());
				assert(!projectile.Update(1, {}, {}));
			}
			{
				EnemyShot shot;
				shot.position = {-8, 0.6f, 0}; shot.direction = {1, 0, 0}; shot.speed = 40;
				EnemyProjectile projectile(sphere.get(), &camera, &testMap, texture, shot);
				assert(!projectile.Update(1, {0, 0.4f, 0}, {0, 0.4f, 0}) && !projectile.IsAlive()); // 壁が手前。
				shot.position = {0, 0.6f, 0}; shot.direction = {0, 0, 1}; shot.range = 2;
				EnemyProjectile shortRange(sphere.get(), &camera, &testMap, texture, shot);
				assert(!shortRange.Update(1, {0, 0.4f, 6}, {0, 0.4f, 6}) && !shortRange.IsAlive());
				shot.range = 24; shot.speed = 8; shot.position = {-1.5f, 0.6f, 4}; shot.direction = {1, 0, 0};
				EnemyProjectile crossing(sphere.get(), &camera, &testMap, texture, shot);
				assert(!crossing.Update(0.01f, {0, 0.4f, 6}, {0, 0.4f, 6}));
				assert(crossing.Update(0.4f, {0, 0.4f, 6}, {0, 0.4f, 2}) == 6.0f); // 相対移動で接触。
				EnemyProjectile newborn(sphere.get(), &camera, &testMap, texture, shot);
				assert(!newborn.Update(0.4f, {0, 0.4f, 6}, {0, 0.4f, 2})); // 誕生前の移動へは遡及しない。
			}
			{
				target.ResetForRun({0, 0.4f, 0});
				auto blocked = createRanged({-8, 0.4f, 0});
				for (int frame = 0; frame < 20; ++frame)
				{
					blocked->Update(0.1f);
					assert(blocked->GetAttack().GetState() == RangedEnemyAttack::State::Move && !blocked->ConsumeShot());
				}
			}
			for (const bool killAfterFire : {false, true})
			{
				target.ResetForRun({0, 0.4f, 6});
				auto enemy = createRanged({0, 0.4f, 0});
				beginAim(*enemy);
				if (killAfterFire) { advanceFire(*enemy); }
				assert(enemy->TakeHit(enemy->GetHp()));
				assert(!enemy->ConsumeShot()); // 予告中・発射した同フレームの撃破で弾を出さない。
				enemy->Update(0.8f);
				assert(!enemy->ConsumeShot());
			}
			{
				target.ResetForRun({0, 0.4f, 4});
				EnemyManager manager;
				manager.Initialize(walkModel.get(), &camera, &testMap, &target, box.get(), texture, sphere.get(), circles);
				assert(manager.TrySpawn({0, 0, 1, PhaseController::SpawnPattern::Front, PhaseController::EnemyKind::Ranged}, 50));
				for (int frame = 0; frame < 40 && manager.GetProjectileCount() == 0; ++frame)
				{
					manager.Update(0.1f);
					manager.ResolvePlayerAttacks(target, 0.1f);
					draw(nullptr, nullptr, &manager);
				}
				assert(manager.GetProjectileCount() > 0);
				manager.DefeatAll();
				manager.ResolvePlayerAttacks(target, 0.1f);
				assert(manager.GetProjectileCount() == 0);
			}
		}
		// ゲーム終了後の2D画面も、実テクスチャ・フェード・破棄まで確認する。
		const auto drawScreen = [](auto& scene)
		{
			GameTime::SetTimeScale(6.0f);
			for (int frame = 0; frame < 40; ++frame)
			{
				assert(!KamataEngine::Update());
				ImGuiManager::GetInstance()->Begin();
				scene.Update();
				ImGuiManager::GetInstance()->End();
				DirectXCommon::GetInstance()->PreDraw();
				scene.Draw();
				ImGuiManager::GetInstance()->Draw();
				DirectXCommon::GetInstance()->PostDraw();
			}
			assert(!scene.IsFinished()); // 決定入力なしでは自動で次の画面へ進まない。
		};
		{ ClearScene clear; clear.Initialize(); drawScreen(clear); }
		{ TitleScene title; title.Initialize(); drawScreen(title); }
	}
	KamataEngine::Finalize();
	std::ofstream("../Generated/phase-flow-smoke-result.txt") << "PASS: ranged aim/draw/locked shot, projectile damage/wall/range/relative motion, death cancellation and wave cleanup; mixed phases; melee; boss; clear/title\n";
	return 0;
}
