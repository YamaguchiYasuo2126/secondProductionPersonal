#include "WalkEnemy.h"
#include "Player.h"
#include "TopDownMap.h"
#include "MyMathUtility.h"
#include "MeleeCollision.h"
#include <algorithm>
#include <cmath>

using namespace KamataEngine;

void WalkEnemy::InitializeWalkEnemy(Model* model, Model* markerModel, Camera* camera,
	const TopDownMap* map, const Player* player, const Vector3& position, uint32_t whiteTexture, float maxHp, const CircleAssets& circles)
{
	BaseEnemy::Initialize(model, camera, map, position, {0, 0, 1}, maxHp);
	target_ = player;
	terrain_ = map;
	drawCamera_ = camera;
	markerModel_ = markerModel;
	whiteTexture_ = whiteTexture;
	attackArea_.Initialize(circles, map);
	hitPlayer_ = false;
	attack_.Reset(0.06f + static_cast<float>(GetId() % 5) * 0.07f);
	markerColor_.Initialize();
	for (auto& marker : markers_) { marker.Initialize(); }
	markerVisible_.fill(false);
}

void WalkEnemy::Update(float deltaSeconds)
{
	BeginFrame();
	if (UpdateDeath(deltaSeconds)) { markerVisible_.fill(false); return; }
	if (!target_ || target_->IsDead()) { return; }
	const Vector3& target = target_->GetWorldTransform().translation_;
	const float dx = target.x - worldTransform_.translation_.x;
	const float dz = target.z - worldTransform_.translation_.z;
	const float distance = std::hypot(dx, dz);
	const bool detected = alwaysChase_ || distance <= kDetectRange;
	const bool wasChasing = attack_.GetState() == WalkEnemyAttack::State::Chase;
	// 攻撃開始後は向きを追い直さない。横や背後へ回ると予告どおりに避けられる。
	if (wasChasing && detected && distance > 0.001f)
	{
		direction_ = {dx / distance, 0, dz / distance};
		worldTransform_.rotation_.y = std::atan2(direction_.x, direction_.z);
	}
	const bool clearPath = terrain_ && !terrain_->SegmentHitsSolid(
		worldTransform_.translation_.x, worldTransform_.translation_.z, target.x, target.z);
	const auto serial = attack_.GetSerial();
	attack_.Update(deltaSeconds, detected && clearPath && distance <= 1.2f);
	if (serial != attack_.GetSerial()) { hitPlayer_ = false; }
	if (wasChasing && attack_.GetState() == WalkEnemyAttack::State::Chase && detected)
	{
		MoveForward((std::min)(kWalkSpeed * (std::max)(0.0f, deltaSeconds), (std::max)(0.0f, distance - kStopDistance)));
	}
	// 仮モデル全体の傾きで、構え→振り下ろし→戻りを補助する。論理位置は変えない。
	worldTransform_.rotation_.x = attack_.GetState() == WalkEnemyAttack::State::Windup ? -0.22f * attack_.GetWindupRatio()
		: attack_.IsActiveThisFrame() ? 0.24f : attack_.GetState() == WalkEnemyAttack::State::Recovery ? 0.24f * (1.0f - attack_.GetRecoveryRatio()) : 0.0f;
	UpdateMatrix();
	UpdateMarkers();
}

bool WalkEnemy::TryAttackPlayer(Player& player)
{
	if (!IsHittable() || hitPlayer_ || !terrain_ || !attack_.IsActiveThisFrame()) { return false; }
	const auto& source = worldTransform_.translation_;
	const auto& target = player.GetWorldTransform().translation_;
	if (!MeleeCollision::SectorHitsCircle(target.x - source.x, target.z - source.z,
		direction_.x, direction_.z, WalkEnemyAttack::kRange, WalkEnemyAttack::kHalfAngle, TopDownMap::kPlayerRadius)) { return false; }
	if (terrain_->SegmentHitsSolid(source.x, source.z, target.x, target.z)) { return false; }
	// Player側の回避無敵・被弾無敵を共通利用し、1回の攻撃で1回だけ減らす。
	if (!player.TakeDamage(WalkEnemyAttack::kDamage)) { return false; }
	hitPlayer_ = true;
	return true;
}

void WalkEnemy::UpdateMarkers()
{
	markerVisible_.fill(false);
	const bool warning = attack_.GetState() == WalkEnemyAttack::State::Windup;
	if ((!warning && !attack_.IsActiveThisFrame()) || !terrain_ || !markerModel_) { return; }
	if (attackArea_.IsAvailable())
	{
		const auto& position = worldTransform_.translation_;
		attackArea_.SetShape({position.x, 0.04f, position.z}, WalkEnemyAttack::kRange,
			worldTransform_.rotation_.y, WalkEnemyAttack::kHalfAngle);
		return;
	}
	markerColor_.SetColor(warning ? Vector4{1, 0.65f + attack_.GetWindupRatio() * 0.25f, 0.08f, 0.9f} : Vector4{1, 0.15f, 0.05f, 1});
	for (std::size_t index = 0; index < markers_.size(); ++index)
	{
		float angle = 0.0f, distance = WalkEnemyAttack::kRange;
		if (index < 17)
		{
			angle = -WalkEnemyAttack::kHalfAngle + static_cast<float>(index) / 16.0f * WalkEnemyAttack::kHalfAngle * 2.0f;
		}
		else
		{
			angle = index < 21 ? -WalkEnemyAttack::kHalfAngle : WalkEnemyAttack::kHalfAngle;
			distance *= static_cast<float>((index - 17) % 4 + 1) / 5.0f;
		}
		const float yaw = worldTransform_.rotation_.y + angle;
		auto& marker = markers_[index];
		marker.translation_ = {worldTransform_.translation_.x + std::sin(yaw) * distance, 0.035f,
			worldTransform_.translation_.z + std::cos(yaw) * distance};
		if (terrain_->SegmentHitsSolid(worldTransform_.translation_.x, worldTransform_.translation_.z, marker.translation_.x, marker.translation_.z)) { continue; }
		marker.scale_ = {0.09f, warning ? 0.035f : 0.10f, 0.09f};
		marker.matWorld_ = MyMathUtility::MakeAffineMatrix(marker.scale_, marker.rotation_, marker.translation_);
		marker.TransferMatrix();
		markerVisible_[index] = true;
	}
}

void WalkEnemy::Draw() const
{
	BaseEnemy::Draw();
	if (!IsHittable() || !markerModel_) { return; }
	if (attackArea_.IsAvailable())
	{
		const bool warning = attack_.GetState() == WalkEnemyAttack::State::Windup;
		if (warning || attack_.IsActiveThisFrame())
		{
			attackArea_.Draw(*drawCamera_, warning ? Vector4{1, 0.6f, 0.05f, 0.18f} : Vector4{1, 0.1f, 0.03f, 0.3f},
				warning ? Vector4{1, 0.8f, 0.1f, 0.95f} : Vector4{1, 0.15f, 0.05f, 1}, warning ? attack_.GetWindupRatio() : 1.0f);
		}
		return;
	}
	for (std::size_t index = 0; index < markers_.size(); ++index)
	{
		if (markerVisible_[index]) { markerModel_->Draw(markers_[index], *drawCamera_, whiteTexture_, &markerColor_); }
	}
}
