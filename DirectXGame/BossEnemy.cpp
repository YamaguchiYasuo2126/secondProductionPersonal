#include "BossEnemy.h"
#include "Player.h"
#include "TopDownMap.h"
#include "MyMathUtility.h"
#include "ProjectileCollision.h"
#include <cmath>
#include <numbers>

using namespace KamataEngine;

void BossEnemy::InitializeBoss(Model* model, Model* markerModel, Camera* camera,
	const TopDownMap* map, const Player* player, const Vector3& position, uint32_t whiteTexture, float maxHp, const CircleAssets& circles)
{
	BaseEnemy::Initialize(model, camera, map, position, {0, 0, 1}, maxHp);
	player_ = player;
	terrain_ = map;
	drawCamera_ = camera;
	markerModel_ = markerModel;
	whiteTexture_ = whiteTexture;
	attackArea_.Initialize(circles, map);
	hitRadius_ = 1.1f;
	collisionRadius_ = 0.9f;
	worldTransform_.scale_ = {2.2f, 2.2f, 2.2f};
	behavior_.Reset();
	markerColor_.Initialize();
	for (auto& marker : markers_) { marker.Initialize(); }
	UpdateMatrix();
	UpdateMarkers();
}

void BossEnemy::Update(float deltaSeconds)
{
	BeginFrame();
	if (UpdateDeath(deltaSeconds)) { markerVisible_.fill(false); return; }
	if (!player_ || player_->IsDead()) { return; }
	const auto& target = player_->GetWorldTransform().translation_;
	const float dx = target.x - worldTransform_.translation_.x;
	const float dz = target.z - worldTransform_.translation_.z;
	const float distance = std::hypot(dx, dz);
	if (behavior_.GetState() == BossBehavior::State::Chase && distance > 0.001f)
	{
		direction_ = {dx / distance, 0, dz / distance};
		worldTransform_.rotation_.y = std::atan2(direction_.x, direction_.z);
	}
	const auto serial = behavior_.GetAttackSerial();
	behavior_.Update(deltaSeconds, distance, GetHp() <= GetMaxHp() * 0.5f);
	if (serial != behavior_.GetAttackSerial())
	{
		// 予告開始時に狙いと中心を固定し、回避先を追い直す理不尽な攻撃にしない。
		attackOrigin_ = worldTransform_.translation_;
		hitPlayer_ = false;
	}
	if (behavior_.GetState() == BossBehavior::State::Chase)
	{
		MoveForward((std::min)((std::max)(0.0f, distance - 2.6f), 3.4f * deltaSeconds));
	}
	if (behavior_.GetRushMoveSeconds() > 0.0f) { MoveForward(18.0f * behavior_.GetRushMoveSeconds()); }
	// 予備動作と硬直は少し身を沈める。移動・命中判定の中心は変えない。
	worldTransform_.scale_.y = behavior_.GetState() == BossBehavior::State::Windup ? 1.8f : 2.2f;
	UpdateMatrix();
	UpdateMarkers();
}

bool BossEnemy::TryAttackPlayer(Player& player)
{
	if (!IsHittable() || hitPlayer_ || !behavior_.IsActiveThisFrame()) { return false; }
	const auto& target = player.GetWorldTransform().translation_;
	bool overlaps = false;
	if (behavior_.IsRush())
	{
		// 突進中に1フレームで通過しても、前後位置の区間でプレイヤーを捕らえる。
		const auto& previous = GetPreviousPosition();
		const auto& current = worldTransform_.translation_;
		overlaps = ProjectileCollision::FirstHitFraction({previous.x, previous.z}, {current.x, current.z},
			{target.x, target.z}, {target.x, target.z}, 1.1f + TopDownMap::kPlayerRadius).has_value();
	}
	else { overlaps = std::hypot(target.x - attackOrigin_.x, target.z - attackOrigin_.z) <= kSlamRadius + TopDownMap::kPlayerRadius; }
	const auto& source = behavior_.IsRush() ? worldTransform_.translation_ : attackOrigin_;
	if (!overlaps || terrain_->SegmentHitsSolid(source.x, source.z, target.x, target.z)) { return false; }
	if (!player.TakeDamage(behavior_.IsRush() ? 25.0f : 20.0f)) { return false; }
	hitPlayer_ = true;
	return true;
}

void BossEnemy::UpdateMarkers()
{
	markerVisible_.fill(false);
	const bool warning = behavior_.GetState() == BossBehavior::State::Windup;
	const bool active = behavior_.IsActiveThisFrame();
	if (!warning && !active) { return; }
	if (!behavior_.IsRush() && attackArea_.IsAvailable())
	{
		attackArea_.SetShape({attackOrigin_.x, 0.04f, attackOrigin_.z}, kSlamRadius);
		return;
	}
	markerColor_.SetColor(active ? Vector4{1.0f, 0.2f, 0.05f, 1.0f}
		: Vector4{1.0f, 0.6f + 0.3f * behavior_.GetWindupRatio(), 0.08f, 0.9f});
	for (std::size_t index = 0; index < markers_.size(); ++index)
	{
		auto& part = markers_[index];
		if (behavior_.IsRush())
		{
			// 突進の左右の縁を示す。予告は壁より先へ描かない。
			const float along = static_cast<float>(index / 2) * 0.5f;
			const float side = index % 2 == 0 ? -1.1f : 1.1f;
			part.translation_ = {attackOrigin_.x + direction_.x * along + direction_.z * side, 0.03f,
				attackOrigin_.z + direction_.z * along - direction_.x * side};
			part.scale_ = {0.16f, 0.04f, 0.16f};
		}
		else
		{
			const float angle = static_cast<float>(index) / static_cast<float>(markers_.size()) * 2.0f * std::numbers::pi_v<float>;
			part.translation_ = {attackOrigin_.x + std::sin(angle) * kSlamRadius, 0.03f,
				attackOrigin_.z + std::cos(angle) * kSlamRadius};
			part.scale_ = {0.24f, active ? 0.18f : 0.04f, 0.24f};
		}
		if (terrain_->SegmentHitsSolid(attackOrigin_.x, attackOrigin_.z, part.translation_.x, part.translation_.z)) { continue; }
		part.matWorld_ = MyMathUtility::MakeAffineMatrix(part.scale_, part.rotation_, part.translation_);
		part.TransferMatrix();
		markerVisible_[index] = true;
	}
}

void BossEnemy::Draw() const
{
	BaseEnemy::Draw();
	if (!markerModel_ || !IsHittable()) { return; }
	if (!behavior_.IsRush() && attackArea_.IsAvailable())
	{
		const bool warning = behavior_.GetState() == BossBehavior::State::Windup;
		if (warning || behavior_.IsActiveThisFrame())
		{
			attackArea_.Draw(*drawCamera_, warning ? Vector4{1, 0.5f, 0.05f, 0.18f} : Vector4{1, 0.1f, 0.03f, 0.32f},
				warning ? Vector4{1, 0.75f, 0.1f, 1} : Vector4{1, 0.15f, 0.05f, 1}, warning ? behavior_.GetWindupRatio() : 1.0f);
		}
		return;
	}
	for (std::size_t index = 0; index < markers_.size(); ++index)
	{
		if (markerVisible_[index]) { markerModel_->Draw(markers_[index], *drawCamera_, whiteTexture_, &markerColor_); }
	}
}
