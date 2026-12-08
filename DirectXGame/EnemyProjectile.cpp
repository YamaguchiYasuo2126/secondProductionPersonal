#include "EnemyProjectile.h"
#include "TopDownMap.h"
#include "ProjectileCollision.h"
#include "MyMathUtility.h"
#include <algorithm>
#include <cassert>
#include <limits>

using namespace KamataEngine;

EnemyProjectile::EnemyProjectile(Model* sphere, Camera* camera, const TopDownMap* map, uint32_t whiteTexture, const EnemyShot& shot)
	: shot_(shot), sphere_(sphere), camera_(camera), map_(map), whiteTexture_(whiteTexture)
{
	assert(sphere && camera && map);
	transform_.Initialize();
	transform_.translation_ = shot.position;
	transform_.scale_ = {shot.radius, shot.radius, shot.radius};
	color_.Initialize();
	color_.SetColor({1.0f, 0.12f, 0.15f, 1.0f});
	UpdateMatrix();
}

std::optional<float> EnemyProjectile::Update(float seconds, const Vector3& previousPlayer, const Vector3& player)
{
	if (!alive_) { return std::nullopt; }
	const float dt = (std::max)(0.0f, seconds);
	const float fullDistance = shot_.speed * dt;
	const float distance = (std::min)(fullDistance, (std::max)(0.0f, shot_.range - traveled_));
	const auto start = transform_.translation_;
	const Vector3 end = {start.x + shot_.direction.x * distance, start.y, start.z + shot_.direction.z * distance};
	const auto wall = map_->FirstSolidHitFraction(start.x, start.z, end.x, end.z);
	const auto& playerStart = firstUpdate_ ? player : previousPlayer;
	const float fraction = fullDistance > 0.0f ? distance / fullDistance : 0.0f;
	const ProjectileCollision::XZ playerEnd = {playerStart.x + (player.x - playerStart.x) * fraction,
		playerStart.z + (player.z - playerStart.z) * fraction};
	const auto hit = ProjectileCollision::FirstHitFraction({start.x, start.z}, {end.x, end.z},
		{playerStart.x, playerStart.z}, playerEnd, shot_.radius + TopDownMap::kPlayerRadius);
	firstUpdate_ = false;
	if (hit && *hit < wall.value_or((std::numeric_limits<float>::infinity)()))
	{
		alive_ = false;
		return shot_.damage;
	}
	if (wall || traveled_ + distance >= shot_.range) { alive_ = false; return std::nullopt; }
	traveled_ += distance;
	transform_.translation_ = end;
	UpdateMatrix();
	return std::nullopt;
}

void EnemyProjectile::UpdateMatrix()
{
	transform_.matWorld_ = MyMathUtility::MakeAffineMatrix(transform_.scale_, transform_.rotation_, transform_.translation_);
	transform_.TransferMatrix();
}

void EnemyProjectile::Draw() const
{
	if (alive_) { sphere_->Draw(transform_, *camera_, whiteTexture_, &color_); }
}
