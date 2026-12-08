#include "BaseEnemy.h"

#include "MyMathUtility.h"
#include "TopDownMap.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>

using namespace KamataEngine;

void BaseEnemy::Initialize(Model* model, Camera* camera, const TopDownMap* map,
	const Vector3& position, const Vector3& direction, float maxHp)
{
	assert(model && camera && map);
	// 方向の Y 成分を無視して正規化し、敵の向きと移動速度を一致させる。
	const float length = std::sqrt(direction.x * direction.x + direction.z * direction.z);
	assert(length > 0.0f);
	model_ = model;
	camera_ = camera;
	map_ = map;
	direction_ = {direction.x / length, 0.0f, direction.z / length};
	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.rotation_.y = std::atan2(direction_.x, direction_.z);
	previousPosition_ = position;
	deathElapsedSeconds_ = 0.0f;
	isDying_ = false;
	isDead_ = false;
	deathPushSpeed_ = 0.0f;
	health_.Reset(maxHp);
	lastDamage_ = 0.0f;
	id_ = ++nextId_;
	UpdateMatrix();
}

void BaseEnemy::BeginFrame()
{
	// 矢はこの位置と更新後の位置を使って、敵の移動区間を判定する。
	previousPosition_ = worldTransform_.translation_;
}

bool BaseEnemy::TakeHit(float damage, const Vector3& hitDirection, float pushSpeed)
{
	if (!IsHittable())
	{
		return false;
	}
	lastDamage_ = health_.ApplyDamage(damage);
	if (lastDamage_ <= 0.0f) { return false; }
	if (!health_.IsEmpty()) { return true; }
	// 致死ダメージを受けた時点から追加の命中を無効にし、次回更新で転倒を進める。
	isDying_ = true;
	deathElapsedSeconds_ = 0.0f;
	deathPushDirection_ = hitDirection;
	deathPushSpeed_ = pushSpeed;
	return true;
}

bool BaseEnemy::UpdateDeath(float deltaSeconds)
{
	if (!isDying_)
	{
		return false;
	}
	deathElapsedSeconds_ += (std::max)(0.0f, deltaSeconds);
	// 0～1 の進行度で前方へ90度倒し、演出完了までその姿勢を保つ。
	const float progress = (std::min)(deathElapsedSeconds_ / kFallDuration, 1.0f);
	// フィニッシュでは倒れながら短く押し出す。地形判定を通して壁抜けを防ぐ。
	if (deathPushSpeed_ > 0.0f && progress < 1.0f)
	{
		const Vector3 savedDirection = direction_;
		direction_ = deathPushDirection_;
		MoveForward(deathPushSpeed_ * deltaSeconds * (1.0f - progress));
		direction_ = savedDirection;
	}
	worldTransform_.rotation_.x = progress * (std::numbers::pi_v<float> * 0.5f);
	isDead_ = deathElapsedSeconds_ >= kRemoveAfter;
	UpdateMatrix();
	return true;
}

void BaseEnemy::MoveForward(float distance)
{
	if (distance <= 0.0f)
	{
		return;
	}

	// 一度に大きく移動して壁を飛び越えないよう、距離を分割する。
	constexpr float kMaxStep = TopDownMap::kTileSize * 0.25f;
	const int steps = (std::max)(1, static_cast<int>(std::ceil(distance / kMaxStep)));
	const float stepDistance = distance / steps;
	for (int step = 0; step < steps; ++step)
	{
		const float startX = worldTransform_.translation_.x;
		const float startZ = worldTransform_.translation_.z;
		const auto isBlocked = [this, startX, startZ, stepDistance](float ratio)
		{
			return map_->CollidesWithSolid(
				startX + direction_.x * stepDistance * ratio,
				startZ + direction_.z * stepDistance * ratio,
				collisionRadius_);
		};
		if (!isBlocked(1.0f))
		{
			worldTransform_.translation_.x += direction_.x * stepDistance;
			worldTransform_.translation_.z += direction_.z * stepDistance;
			continue;
		}

		// 移動可能な地点と壁内の地点の中間を探し、接触直前へ寄せる。
		float freeRatio = 0.0f;
		float blockedRatio = 1.0f;
		for (int i = 0; i < 10; ++i)
		{
			const float middle = (freeRatio + blockedRatio) * 0.5f;
			if (isBlocked(middle)) { blockedRatio = middle; }
			else { freeRatio = middle; }
		}
		worldTransform_.translation_.x = startX + direction_.x * stepDistance * freeRatio;
		worldTransform_.translation_.z = startZ + direction_.z * stepDistance * freeRatio;
		break;
	}
	UpdateMatrix();
}

void BaseEnemy::UpdateMatrix()
{
	worldTransform_.matWorld_ = MyMathUtility::MakeAffineMatrix(
		worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
}

void BaseEnemy::Draw() const
{
	if (!isDead_)
	{
		model_->Draw(worldTransform_, *camera_);
	}
}
