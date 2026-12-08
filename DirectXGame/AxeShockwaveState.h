#pragma once

#include "Axe.h"
#include <algorithm>
#include <unordered_set>

// 衝撃波の半径・寿命・命中済みID。描画や敵の所有権とは切り離し、着地時の性能を保持する。
class AxeShockwaveState {
public:
	static constexpr float kExpandSeconds = 0.3f;
	static constexpr float kLifetime = 0.45f;
	explicit AxeShockwaveState(const Axe::Shockwave& impact) : impact_(impact) {}
	void Update(float seconds)
	{
		const float previous = elapsed_;
		elapsed_ += (std::max)(0.0f, seconds);
		// 大きなフレームでも、広がっていた時間区間の命中を最後に1回調べる。
		damageWindow_ = previous < kExpandSeconds;
	}
	float Radius() const { return impact_.radius * std::clamp(elapsed_ / kExpandSeconds, 0.0f, 1.0f); }
	float Elapsed() const { return elapsed_; }
	const Axe::Shockwave& Impact() const { return impact_; }
	bool IsDead() const { return elapsed_ >= kLifetime; }
	bool Reaches(float dx, float dz, float enemyRadius) const
	{
		const float reach = Radius() + enemyRadius;
		return damageWindow_ && dx * dx + dz * dz <= reach * reach;
	}
	bool RegisterHit(uint64_t id)
	{
		return damageWindow_ && (impact_.hits ? impact_.hits->insert(id).second : hitEnemies_.insert(id).second);
	}

private:
	Axe::Shockwave impact_;
	float elapsed_ = 0.0f;
	bool damageWindow_ = true;
	std::unordered_set<uint64_t> hitEnemies_;
};
