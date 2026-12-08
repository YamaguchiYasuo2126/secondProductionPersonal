#include "AxeSlash.h"
#include "BaseEnemy.h"
#include "ProjectileCollision.h"
#include "TopDownMap.h"
#include <algorithm>
#include <cmath>

using namespace KamataEngine;

AxeSlash::AxeSlash(const CircleAssets& assets, Camera* camera, const TopDownMap* map,
	const Vector3& origin, const Vector3& direction, const Axe::SlashAttack& attack)
	: camera_(camera), map_(map), position_(origin), direction_(direction), origin_(origin), attack_(attack)
{
	if (!attack_.hits) { attack_.hits = std::make_shared<std::unordered_set<uint64_t>>(); }
	visual_.Initialize(assets, map);
	UpdateVisual();
}

std::vector<AxeSlash::Hit> AxeSlash::Update(float seconds, std::span<BaseEnemy* const> enemies)
{
	std::vector<Hit> result;
	if (!alive_) { return result; }
	const auto start = position_;
	const float full = kSpeed * (std::max)(0.0f, seconds);
	const float distance = (std::min)(full, (std::max)(0.0f, attack_.range - traveled_));
	const Vector3 end{start.x + direction_.x * distance, start.y, start.z + direction_.z * distance};
	const auto wall = map_->FirstSolidHitFraction(start.x, start.z, end.x, end.z);
	const float frame = full > 0 ? distance / full : 0;
	for (auto* enemy : enemies)
	{
		if (!enemy->IsHittable() || attack_.hits->contains(enemy->GetId())) { continue; }
		const auto& before = enemy->GetPreviousPosition();
		const auto& after = enemy->GetWorldTransform().translation_;
		if (attack_.innerRadius > 0 && std::hypot(after.x - origin_.x, after.z - origin_.z) <= attack_.innerRadius + enemy->GetHitRadius()) { continue; }
		const auto hit = ProjectileCollision::FirstHitFraction({start.x, start.z}, {end.x, end.z},
			{before.x, before.z}, {before.x + (after.x - before.x) * frame, before.z + (after.z - before.z) * frame}, kRadius + enemy->GetHitRadius());
		if (!hit || *hit >= wall.value_or(2.0f) || map_->SegmentHitsSolid(start.x, start.z, after.x, after.z)) { continue; }
		if (!attack_.hits->insert(enemy->GetId()).second) { continue; }
		result.push_back({enemy, {start.x + (end.x - start.x) * *hit, start.y, start.z + (end.z - start.z) * *hit}, direction_, attack_.damage});
	}
	position_ = end;
	traveled_ += distance;
	if (wall || traveled_ >= attack_.range) { alive_ = false; }
	UpdateVisual();
	return result;
}

void AxeSlash::UpdateVisual()
{
	visual_.SetShape({position_.x, 0.08f, position_.z}, 0.85f, std::atan2(direction_.x, direction_.z), 1.25f);
}

void AxeSlash::Draw()
{
	if (alive_)
	{
		const float fade = (std::min)(1.0f, (attack_.range - traveled_) / 1.5f);
		visual_.Draw(*camera_, {0.2f, 0.8f, 1, 0.18f * fade}, {0.45f, 0.95f, 1, fade});
	}
}
