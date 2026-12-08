#include "RangedEnemy.h"
#include "Player.h"
#include "TopDownMap.h"
#include "MyMathUtility.h"
#include <cmath>
#include <utility>

using namespace KamataEngine;

void RangedEnemy::InitializeRangedEnemy(Model* model, Model* box, Camera* camera, const TopDownMap* map,
	const Player* target, const Vector3& position, uint32_t whiteTexture, float maxHp)
{
	BaseEnemy::Initialize(model, camera, map, position, {0, 0, 1}, maxHp);
	target_ = target;
	map_ = map;
	body_ = model;
	box_ = box;
	camera_ = camera;
	whiteTexture_ = whiteTexture;
	worldTransform_.scale_ = {0.9f, 1.2f, 0.9f};
	attack_.Reset(0.5f + static_cast<float>(GetId() % 4) * 0.12f);
	bodyColor_.Initialize();
	bodyColor_.SetColor({0.75f, 0.5f, 1.0f, 1});
	borderColor_.Initialize();
	borderColor_.SetColor({0.12f, 0.025f, 0.02f, 0.9f});
	warningColor_.Initialize();
	badgeColor_.Initialize();
	badgeColor_.SetColor({0.85f, 0.45f, 1, 1});
	for (auto& part : parts_) { part.Initialize(); }
	UpdateMatrix();
	UpdateVisuals();
}

void RangedEnemy::Update(float seconds)
{
	BeginFrame();
	pendingShot_.reset();
	if (UpdateDeath(seconds)) { return; }
	if (!target_ || target_->IsDead()) { return; }
	const auto& target = target_->GetWorldTransform().translation_;
	const auto& position = worldTransform_.translation_;
	const float dx = target.x - position.x, dz = target.z - position.z;
	const float distance = std::hypot(dx, dz);
	const bool moving = attack_.GetState() == RangedEnemyAttack::State::Move;
	if (moving && distance > 0.001f)
	{
		direction_ = {dx / distance, 0, dz / distance};
		worldTransform_.rotation_.y = std::atan2(direction_.x, direction_.z);
	}
	const bool canAim = distance <= RangedEnemyAttack::kAimDistance &&
		!map_->SegmentHitsSolid(position.x, position.z, target.x, target.z);
	attack_.Update(seconds, canAim);
	if (moving && attack_.GetState() == RangedEnemyAttack::State::Move)
	{
		// 見通しがない間は接近する。射撃中は移動も旋回も止め、避けられる予告を保つ。
		const float stop = canAim ? RangedEnemyAttack::kStopDistance : 0.95f;
		MoveForward((std::min)(2.5f * (std::max)(0.0f, seconds), (std::max)(0.0f, distance - stop)));
	}
	if (attack_.JustFired())
	{
		EnemyShot shot;
		shot.direction = direction_;
		shot.position = {position.x + direction_.x * 0.75f, position.y + 0.2f, position.z + direction_.z * 0.75f};
		pendingShot_ = shot;
	}
	worldTransform_.rotation_.x = attack_.GetState() == RangedEnemyAttack::State::Aim ? -0.12f * attack_.GetAimRatio() : 0.0f;
	UpdateMatrix();
	UpdateVisuals();
}

std::optional<EnemyShot> RangedEnemy::ConsumeShot()
{
	auto shot = std::exchange(pendingShot_, std::nullopt);
	return IsHittable() ? shot : std::nullopt; // 矢・斧で同フレームに倒された敵は発射しない。
}

void RangedEnemy::UpdateVisuals()
{
	const auto& position = worldTransform_.translation_;
	const Vector3 start = {position.x + direction_.x * 0.75f, 0.04f, position.z + direction_.z * 0.75f};
	const float range = EnemyShot{}.range;
	const auto wall = map_->FirstSolidHitFraction(start.x, start.z, start.x + direction_.x * range, start.z + direction_.z * range);
	warningLength_ = range * wall.value_or(1.0f);
	const float progress = attack_.GetAimRatio();
	warningColor_.SetColor({1, 0.85f - progress * 0.45f, 0.05f, 1});
	for (std::size_t index = 0; index < 2; ++index)
	{
		const float length = warningLength_ * (index == 0 ? 1.0f : progress);
		parts_[index].translation_ = {start.x + direction_.x * length * 0.5f,
			index == 0 ? 0.035f : 0.065f, start.z + direction_.z * length * 0.5f};
		parts_[index].rotation_.y = worldTransform_.rotation_.y;
		parts_[index].scale_ = {EnemyShot{}.radius + (index == 0 ? 0.06f : 0.0f), 0.015f, length * 0.5f};
	}
	parts_[2].translation_ = {position.x, position.y + 1.2f, position.z};
	parts_[2].rotation_.y = 0.785398f;
	parts_[2].scale_ = {0.13f, 0.13f, 0.13f};
	for (auto& part : parts_)
	{
		part.matWorld_ = MyMathUtility::MakeAffineMatrix(part.scale_, part.rotation_, part.translation_);
		part.TransferMatrix();
	}
}

void RangedEnemy::Draw() const
{
	if (IsDead()) { return; }
	body_->Draw(worldTransform_, *camera_, &bodyColor_);
	if (!box_ || !IsHittable()) { return; }
	box_->Draw(parts_[2], *camera_, whiteTexture_, &badgeColor_);
	if (attack_.GetState() == RangedEnemyAttack::State::Aim && warningLength_ > 0.01f)
	{
		box_->Draw(parts_[0], *camera_, whiteTexture_, &borderColor_);
		if (attack_.GetAimRatio() > 0.001f) { box_->Draw(parts_[1], *camera_, whiteTexture_, &warningColor_); }
	}
}
