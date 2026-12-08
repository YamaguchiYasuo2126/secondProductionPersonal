#include "EnemyManager.h"
#include "Player.h"
#include "TopDownMap.h"
#include "WalkEnemy.h"
#include "BossEnemy.h"
#include "RangedEnemy.h"
#include <algorithm>
#include <cmath>
#include <limits>

void EnemyManager::Initialize(KamataEngine::Model* walkModel, KamataEngine::Camera* camera,
	const TopDownMap* map, const Player* player, KamataEngine::Model* markerModel, uint32_t whiteTexture, KamataEngine::Model* projectileModel, const CircleAssets& circles)
{
	Clear();
	walkModel_ = walkModel;
	camera_ = camera;
	map_ = map;
	player_ = player;
	markerModel_ = markerModel;
	projectileModel_ = projectileModel;
	whiteTexture_ = whiteTexture;
	circles_ = circles;
}

void EnemyManager::Clear() { projectiles_.clear(); enemies_.clear(); }

bool EnemyManager::TrySpawn(const PhaseController::SpawnRequest& request, float baseHp)
{
	if (!walkModel_ || !camera_ || !map_ || !player_) { return false; }
	if (request.kind == PhaseController::EnemyKind::Boss && !markerModel_) { return false; }
	if (request.kind == PhaseController::EnemyKind::Ranged && (!markerModel_ || !projectileModel_)) { return false; }
	const float spawnRadius = request.kind == PhaseController::EnemyKind::Boss ? 0.9f : 0.4f;
	const auto& playerPosition = player_->GetWorldTransform().translation_;
	const auto facing = player_->GetFacingDirection();
	constexpr float kPi = 3.14159265f;
	float angle = std::atan2(facing.x, facing.z);
	switch (request.pattern)
	{
	case PhaseController::SpawnPattern::Front:
		angle += (static_cast<float>(request.spawnIndex % 3) - 1.0f) * 0.6f;
		break;
	case PhaseController::SpawnPattern::Sides:
		angle += request.spawnIndex % 2 == 0 ? kPi * 0.5f : -kPi * 0.5f;
		break;
	case PhaseController::SpawnPattern::Surround:
		angle += static_cast<float>(request.spawnIndex) * 2.4f;
		break;
	}
	float bestScore = (std::numeric_limits<float>::max)();
	KamataEngine::Vector3 bestPosition{};
	const auto consider = [&](float x, float z, bool tiledPosition)
	{
		const float dx = x - playerPosition.x, dz = z - playerPosition.z;
		const float distance = std::sqrt(dx * dx + dz * dz);
		// 密着出現・遠すぎる出現を防ぐ。現行AIには経路探索がないため直進できる床を使う。
		if (distance < 4.0f || distance > 14.0f) { return; }
		if (map_->SegmentHitsSolid(playerPosition.x, playerPosition.z, x, z)) { return; }
		for (const auto& enemy : enemies_)
		{
			if (enemy->GetHp() <= 0.0f) { continue; }
			const auto& position = enemy->GetWorldTransform().translation_;
			const float ex = position.x - x, ez = position.z - z;
			if (ex * ex + ez * ez < 1.4f * 1.4f) { return; }
		}
		// 線だけでは壁の角をかすめるため、敵の半径込みで経路を細かく確認する。
		const int steps = static_cast<int>(std::ceil(distance / 0.25f));
		for (int step = 0; step <= steps; ++step)
		{
			const float t = static_cast<float>(step) / steps;
			// プレイヤーが壁に密着していても、ボスの生成地点から手前まで安全なら許可する。
			if (distance * t < 2.0f) { continue; }
			if (map_->CollidesWithSolid(playerPosition.x + dx * t, playerPosition.z + dz * t, spawnRadius)) { return; }
		}
		const float alignment = (dx * std::sin(angle) + dz * std::cos(angle)) / distance;
		const float score = (1.0f - alignment) * 8.0f + std::abs(distance - 8.0f) - (tiledPosition ? 1.0f : 0.0f);
		if (score < bestScore) { bestScore = score; bestPosition = {x, 0.4f, z}; }
	};
	// 既存のEnemiesレイヤーは削除せず、近い候補を優先するためのデータとして継続利用する。
	for (const auto& spawn : map_->EnemySpawns()) { consider(spawn.x, spawn.z, true); }
	for (int row = 0; row < map_->Height(); ++row)
	{
		for (int column = 0; column < map_->Width(); ++column)
		{
			if (map_->HasFloor(column, row) && !map_->IsWall(column, row))
			{
				consider(map_->CellX(column), map_->CellZ(row), false);
			}
		}
	}
	if (bestScore == (std::numeric_limits<float>::max)()) { return false; }
	if (request.kind == PhaseController::EnemyKind::Boss)
	{
		auto enemy = std::make_unique<BossEnemy>();
		enemy->InitializeBoss(walkModel_, markerModel_, camera_, map_, player_, bestPosition, whiteTexture_, baseHp * request.hpMultiplier, circles_);
		enemies_.push_back(std::move(enemy));
	}
	else if (request.kind == PhaseController::EnemyKind::Ranged)
	{
		auto enemy = std::make_unique<RangedEnemy>();
		// 近づいて処理する価値を持たせるため、射撃役のHPは近接役の70％にする。
		enemy->InitializeRangedEnemy(walkModel_, markerModel_, camera_, map_, player_, bestPosition, whiteTexture_, baseHp * request.hpMultiplier * 0.7f);
		enemies_.push_back(std::move(enemy));
	}
	else
	{
		auto enemy = std::make_unique<WalkEnemy>();
		enemy->InitializeWalkEnemy(walkModel_, markerModel_, camera_, map_, player_, bestPosition, whiteTexture_, baseHp * request.hpMultiplier, circles_);
		enemy->SetAlwaysChase(true);
		enemies_.push_back(std::move(enemy));
	}
	return true;
}

void EnemyManager::Update(float deltaSeconds)
{
	for (const auto& enemy : enemies_) { enemy->Update(deltaSeconds); }
	// 転倒中は描画のために保持し、演出が終わってから所有権を解放する。
	enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(),
		[](const auto& enemy) { return enemy->IsDead(); }), enemies_.end());
}

void EnemyManager::Draw() const
{
	for (const auto& enemy : enemies_) { enemy->Draw(); }
	for (const auto& projectile : projectiles_) { projectile.Draw(); }
}

std::size_t EnemyManager::GetAliveCount() const
{
	return static_cast<std::size_t>(std::count_if(enemies_.begin(), enemies_.end(),
		[](const auto& enemy) { return enemy->GetHp() > 0.0f; }));
}

std::vector<BaseEnemy*> EnemyManager::GetTargets() const
{
	std::vector<BaseEnemy*> targets;
	targets.reserve(enemies_.size());
	for (const auto& enemy : enemies_) { if (enemy->IsHittable()) { targets.push_back(enemy.get()); } }
	return targets;
}

void EnemyManager::DefeatAll()
{
	for (const auto& enemy : enemies_) { if (enemy->GetHp() > 0.0f) { enemy->TakeHit(enemy->GetHp()); } }
}

bool EnemyManager::ResolvePlayerAttacks(Player& player, float seconds)
{
	bool damaged = false;
	for (const auto& enemy : enemies_)
	{
		damaged |= enemy->TryAttackPlayer(player);
		if (const auto shot = enemy->ConsumeShot(); shot && enemy->IsHittable() && projectileModel_)
		{
			projectiles_.emplace_back(projectileModel_, camera_, map_, whiteTexture_, *shot);
		}
	}
	// 最後の敵を倒した瞬間に残弾も消し、報酬画面へ入る前の被弾を防ぐ。
	if (GetAliveCount() == 0) { projectiles_.clear(); return damaged; }
	for (auto& projectile : projectiles_)
	{
		if (const auto damage = projectile.Update(seconds, player.GetPreviousPosition(), player.GetWorldTransform().translation_))
		{
			damaged |= player.TakeDamage(*damage); // 回避・被弾無敵でも弾は消える。
		}
	}
	projectiles_.remove_if([](const EnemyProjectile& projectile) { return !projectile.IsAlive(); });
	return damaged;
}

const BaseEnemy* EnemyManager::GetBoss() const
{
	for (const auto& enemy : enemies_) { if (enemy->IsBoss() && enemy->GetHp() > 0.0f) { return enemy.get(); } }
	return nullptr;
}
