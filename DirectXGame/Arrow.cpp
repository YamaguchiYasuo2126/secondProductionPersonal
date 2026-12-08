#include "Arrow.h"

#include "BaseEnemy.h"
#include "MyMathUtility.h"
#include "ProjectileCollision.h"
#include "TopDownMap.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <numbers>

using namespace KamataEngine;

Arrow::Arrow(Model* model, Camera* camera, const TopDownMap* map,
	const Vector3& position, const Vector3& direction, const Bow::Shot& shot, Model* trailModel)
	: shot_(shot), model_(model), trailModel_(trailModel), camera_(camera), map_(map), direction_(direction)
{
	assert(model && camera && map);
	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	// +Yへ伸びた矢を+Zへ寝かせてから、発射方向のyawを加える。
	worldTransform_.rotation_ = {std::numbers::pi_v<float> * 0.5f, std::atan2(direction.x, direction.z), 0.0f};
	const float modelScale = shot_.visualScale * kModelScaleFactor;
	worldTransform_.scale_ = {modelScale, modelScale * (shot_.finisher ? 1.2f : 1.0f), modelScale};
	color_.Initialize();
	color_.SetColor({1.0f, 1.0f - shot_.chargeRatio * 0.2f, 1.0f - shot_.chargeRatio * 0.7f, 1.0f});
	if (shot_.finisher) { color_.SetColor({1.0f, 0.8f, 0.25f, 1.0f}); }
	for (size_t i = 0; i < trailTransforms_.size(); ++i)
	{
		trailTransforms_[i].Initialize();
		trailColors_[i].Initialize();
		trailColors_[i].SetColor(shot_.finisher ? Vector4{1.0f, 0.75f, 0.2f, 0.65f}
			: Vector4{0.5f, 0.85f, 1.0f, 0.45f});
	}
	// 生成位置が壁内の場合も、最初の Update で命中を一度だけ通知する。
	UpdateMatrix();
}

std::optional<Arrow::Hit> Arrow::Update(float deltaSeconds, std::span<BaseEnemy* const> enemies)
{
	if (!isAlive_)
	{
		return std::nullopt;
	}

	// 射程を越えるフレームでも、判定区間を残り距離までに切り詰める。
	const float remainingDistance = shot_.range - traveledDistance_;
	if (remainingDistance <= 0.0f)
	{
		isAlive_ = false;
		return std::nullopt;
	}
	const float fullDistance = shot_.speed * (std::max)(0.0f, deltaSeconds);
	const float moveDistance = (std::min)(fullDistance, remainingDistance);
	const float startX = worldTransform_.translation_.x;
	const float startZ = worldTransform_.translation_.z;
	const float nextX = startX + direction_.x * moveDistance;
	const float nextZ = startZ + direction_.z * moveDistance;
	// 壁への最初の命中時点を 0～1 の割合で取得し、敵との命中順に使う。
	const std::optional<float> wallHit = map_->FirstSolidHitFraction(startX, startZ, nextX, nextZ);
	const float wallFraction = wallHit.value_or(1.0f);
	// 射程で移動時間を切った場合、敵の移動も同じ時間範囲にそろえる。
	const float frameFraction = fullDistance > 0.0f ? moveDistance / fullDistance : 0.0f;

	// 全候補の中で、壁より先に当たる最も手前の敵を探す。
	BaseEnemy* firstEnemy = nullptr;
	float firstEnemyFraction = wallHit ? wallFraction : (std::numeric_limits<float>::infinity)();
	for (BaseEnemy* enemy : enemies)
	{
		if (!enemy->IsHittable() || hitEnemies_.contains(enemy->GetId())) { continue; }
		const Vector3& previous = enemy->GetPreviousPosition();
		const Vector3& current = enemy->GetWorldTransform().translation_;
		const ProjectileCollision::XZ enemyEnd = {
			previous.x + (current.x - previous.x) * frameFraction,
			previous.z + (current.z - previous.z) * frameFraction};
		// 矢と敵の相対移動を調べるため、両方がフレーム間で動いても判定できる。
		const std::optional<float> hit = ProjectileCollision::FirstHitFraction(
			{startX, startZ}, {nextX, nextZ}, {previous.x, previous.z}, enemyEnd,
			kHitRadius + enemy->GetHitRadius());
		if (hit && *hit < firstEnemyFraction)
		{
			firstEnemy = enemy;
			firstEnemyFraction = *hit;
		}
	}
	// この矢は最初の1体だけに命中する。ダメージ処理は呼び出し元へ通知する。
	if (firstEnemy)
	{
		const Vector3 position = {startX + (nextX - startX) * firstEnemyFraction,
			worldTransform_.translation_.y, startZ + (nextZ - startZ) * firstEnemyFraction};
		const Hit result{HitType::Enemy, firstEnemy, position, direction_, shot_.finisher, shot_.impactScale, shot_.damage};
		hitEnemies_.insert(firstEnemy->GetId());
		traveledDistance_ += moveDistance * firstEnemyFraction;
		worldTransform_.translation_ = position;
		isAlive_ = false;
		if (shot_.ricochets > 0 && shot_.range > traveledDistance_)
		{
			BaseEnemy* next = nullptr;
			float nearest = (std::min)(6.0f, shot_.range - traveledDistance_);
			for (BaseEnemy* candidate : enemies)
			{
				if (!candidate->IsHittable() || hitEnemies_.contains(candidate->GetId())) { continue; }
				const auto& target = candidate->GetWorldTransform().translation_;
				const float distance = std::hypot(target.x - position.x, target.z - position.z);
				if (distance <= 0.001f || distance > nearest || map_->SegmentHitsSolid(position.x, position.z, target.x, target.z)) { continue; }
				nearest = distance; next = candidate;
			}
			if (next)
			{
				const auto& target = next->GetWorldTransform().translation_;
				direction_ = {(target.x - position.x) / nearest, 0, (target.z - position.z) / nearest};
				--shot_.ricochets;
				shot_.damage *= 0.65f;
				worldTransform_.rotation_.y = std::atan2(direction_.x, direction_.z);
				color_.SetColor({0.3f, 1.0f, 0.9f, 1});
				isAlive_ = true;
				UpdateMatrix();
			}
		}
		return result;
	}
	if (wallHit)
	{
		isAlive_ = false;
		const Vector3 position = {startX + (nextX - startX) * *wallHit,
			worldTransform_.translation_.y, startZ + (nextZ - startZ) * *wallHit};
		// 床なし・マップ外も飛行を止めるが、壁に当たった場合だけ破片を出す。
		if (map_->HasWallAt(position.x, position.z))
		{
			return Hit{HitType::Wall, nullptr, position, direction_, shot_.finisher, shot_.impactScale};
		}
		return std::nullopt;
	}
	if (moveDistance >= remainingDistance)
	{
		isAlive_ = false;
		return std::nullopt;
	}
	worldTransform_.translation_.x = nextX;
	worldTransform_.translation_.z = nextZ;
	traveledDistance_ += moveDistance;
	UpdateMatrix();
	return std::nullopt;
}

void Arrow::Draw() const
{
	if (isAlive_)
	{
		model_->Draw(worldTransform_, *camera_, &color_);
		for (size_t i = 0; trailModel_ && i < trailTransforms_.size(); ++i)
		{
			trailModel_->Draw(trailTransforms_[i], *camera_, &trailColors_[i]);
		}
	}
}

void Arrow::UpdateMatrix()
{
	// translation_は従来の飛行・衝突位置のままにし、描画だけ矢の先端をその位置へ合わせる。
	const float tipOffset = kModelTipY * worldTransform_.scale_.y;
	const Vector3 modelPosition = {worldTransform_.translation_.x - direction_.x * tipOffset,
		worldTransform_.translation_.y, worldTransform_.translation_.z - direction_.z * tipOffset};
	worldTransform_.matWorld_ = MyMathUtility::MakeAffineMatrix(
		worldTransform_.scale_, worldTransform_.rotation_, modelPosition);
	worldTransform_.TransferMatrix();
	for (size_t i = 0; i < trailTransforms_.size(); ++i)
	{
		WorldTransform& trail = trailTransforms_[i];
		const float index = static_cast<float>(i);
		const float distance = tipOffset + 0.25f + index * 0.14f;
		trail.translation_ = {worldTransform_.translation_.x - direction_.x * distance,
			worldTransform_.translation_.y, worldTransform_.translation_.z - direction_.z * distance};
		trail.rotation_.y = worldTransform_.rotation_.y;
		const float width = (0.07f - index * 0.015f) * (shot_.finisher ? 1.4f : 1.0f);
		trail.scale_ = {width, width, width * 2.0f};
		trail.matWorld_ = MyMathUtility::MakeAffineMatrix(trail.scale_, trail.rotation_, trail.translation_);
		trail.TransferMatrix();
	}
}
