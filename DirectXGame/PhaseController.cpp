#include "PhaseController.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

std::vector<PhaseController::Definition> PhaseController::DefaultDefinitions()
{
	// 少数の通常戦2回のあと、基準HPの8倍のボス1体と戦う。
	return {{3, 0.55f, 3, 1.0f, SpawnPattern::Front},
		{6, 0.45f, 4, 1.0f, SpawnPattern::Sides, EnemyKind::Walk,
			{EnemyKind::Walk, EnemyKind::Walk, EnemyKind::Ranged}},
		{1, 0.0f, 1, 8.0f, SpawnPattern::Front, EnemyKind::Boss},
		// ボス強化の試遊用。集団と射撃役を混ぜ、全滅後はクリアシーンへ進む。
		{12, 0.4f, 6, 1.1f, SpawnPattern::Surround, EnemyKind::Walk,
			{EnemyKind::Walk, EnemyKind::Walk, EnemyKind::Ranged}, false}};
}

void PhaseController::Reset(std::vector<Definition> definitions)
{
	for (const auto& definition : definitions)
	{
		if (definition.enemyCount == 0 || definition.maxAlive == 0 ||
			!std::isfinite(definition.spawnInterval) || definition.spawnInterval < 0.0f ||
			!std::isfinite(definition.hpMultiplier) || definition.hpMultiplier <= 0.0f)
		{
			throw std::invalid_argument("Invalid phase definition");
		}
	}
	definitions_ = std::move(definitions);
	phaseIndex_ = 0;
	spawned_ = 0;
	pending_.reset();
	state_ = definitions_.empty() ? State::Complete : State::Preparing;
	timer_ = 0.8f;
}

std::size_t PhaseController::GetRemainingSpawnCount() const
{
	return definitions_.empty() ? 0 : definitions_[phaseIndex_].enemyCount - spawned_;
}

void PhaseController::Update(float deltaSeconds, std::size_t aliveCount)
{
	if (state_ == State::Complete) { return; }
	if (!std::isfinite(deltaSeconds)) { return; }
	const float dt = (std::max)(0.0f, deltaSeconds);
	if (state_ == State::Reward)
	{
		timer_ = (std::max)(0.0f, timer_ - dt);
		if (timer_ <= 0.0f && !definitions_[phaseIndex_].reward)
		{
			state_ = phaseIndex_ + 1 == definitions_.size() ? State::Complete : State::Intermission;
			timer_ = state_ == State::Complete ? 0.0f : 0.8f;
		}
		return;
	}
	if (state_ == State::Preparing || state_ == State::Intermission)
	{
		timer_ = (std::max)(0.0f, timer_ - dt);
		if (timer_ > 0.0f) { return; }
		if (state_ == State::Intermission) { ++phaseIndex_; }
		spawned_ = 0;
		state_ = State::Battle;
	}
	const Definition& definition = definitions_[phaseIndex_];
	// 出現待ちの敵が残っている間は、たとえ生存数0でもクリアにしない。
	if (spawned_ == definition.enemyCount && aliveCount == 0 && !pending_)
	{
		state_ = State::Reward;
		timer_ = 0.9f;
		return;
	}
	if (pending_ || spawned_ == definition.enemyCount) { return; }
	timer_ = (std::max)(0.0f, timer_ - dt);
	if (timer_ <= 0.0f && aliveCount < definition.maxAlive)
	{
		const auto kind = definition.enemyCycle.empty() ? definition.kind : definition.enemyCycle[spawned_ % definition.enemyCycle.size()];
		pending_ = SpawnRequest{phaseIndex_, spawned_, definition.hpMultiplier, definition.pattern, kind};
	}
}

void PhaseController::NotifySpawned()
{
	if (!pending_) { return; }
	++spawned_;
	pending_.reset();
	timer_ = definitions_[phaseIndex_].spawnInterval;
}

bool PhaseController::CompleteReward()
{
	if (!IsRewardReady()) { return false; }
	state_ = phaseIndex_ + 1 == definitions_.size() ? State::Complete : State::Intermission;
	timer_ = state_ == State::Complete ? 0.0f : 0.8f;
	return true;
}
