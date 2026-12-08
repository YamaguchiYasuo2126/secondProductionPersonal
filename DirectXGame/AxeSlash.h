#pragma once
#include "Axe.h"
#include "CircleArea.h"
#include <span>
#include <vector>

class BaseEnemy;
class TopDownMap;

// ringの弧が地面を進む斬撃。敵を貫通し、地形または射程で消える。
// 同じ一振りの命中IDを近接・円形衝撃波・四方の斬撃で共有する。
class AxeSlash {
public:
	struct Hit { BaseEnemy* enemy; KamataEngine::Vector3 position; KamataEngine::Vector3 direction; float damage; };
	AxeSlash(const CircleAssets& assets, KamataEngine::Camera* camera, const TopDownMap* map,
		const KamataEngine::Vector3& origin, const KamataEngine::Vector3& direction, const Axe::SlashAttack& attack);
	std::vector<Hit> Update(float seconds, std::span<BaseEnemy* const> enemies);
	void Draw();
	bool IsAlive() const { return alive_; }
private:
	static constexpr float kSpeed = 14.0f, kRadius = 0.65f;
	CircleArea visual_;
	KamataEngine::Camera* camera_;
	const TopDownMap* map_;
	KamataEngine::Vector3 position_, direction_, origin_;
	Axe::SlashAttack attack_;
	float traveled_ = 0;
	bool alive_ = true;
	void UpdateVisual();
};
