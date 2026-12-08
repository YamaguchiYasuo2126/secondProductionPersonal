#include "BowShotEffect.h"
#include "MyMathUtility.h"
#include <algorithm>
#include <cmath>
#include <numbers>

using namespace KamataEngine;

BowShotEffect::BowShotEffect(Model* boxModel, Camera* camera, uint32_t texture,
	const Vector3& position, const Vector3& direction, const Bow::Shot& shot, const CircleAssets& circles)
	: model_(boxModel), camera_(camera), texture_(texture), origin_(position), direction_(direction), shot_(shot), circles_(circles)
{
	burstTransform_.Initialize();
	burstColor_.Initialize();
	// 短くした発射間隔に表示の余韻も合わせ、次の射撃へ光が重なり続けないようにする。
	duration_ = shot.finisher ? Bow::kFinisherRecovery : Bow::kShotInterval;
	for (size_t i = 0; i < kPieces; ++i)
	{
		transforms_[i].Initialize();
		colors_[i].Initialize();
	}
	UpdateVisuals(); // 発生したフレームから描画可能にする。
}

void BowShotEffect::Update(float deltaSeconds)
{
	elapsed_ = (std::min)(duration_, elapsed_ + (std::max)(0.0f, deltaSeconds));
	UpdateVisuals();
}

void BowShotEffect::UpdateVisuals()
{
	const float progress = elapsed_ / duration_;
	const float yaw = std::atan2(direction_.x, direction_.z);
	const Vector3 right = {direction_.z, 0.0f, -direction_.x};
	if (circles_.ringModel && shot_.comboStep != 2)
	{
		// 矢の進行方向に正対する円。2段目のひねる弧は従来の粒子を使う。
		const float radius = shot_.finisher ? 0.12f + progress * 0.42f : 0.04f + progress * 0.18f;
		const float forward = progress * (shot_.finisher ? 0.7f : 0.35f);
		const float size = radius / CircleAssets::kTextureRadius;
		const float offset = (1.0f - 2.0f * CircleAssets::kCenterU) * size;
		burstTransform_.translation_ = {origin_.x + direction_.x * forward - right.x * offset,
			origin_.y, origin_.z + direction_.z * forward - right.z * offset};
		burstTransform_.rotation_ = {0.0f, yaw, 0.0f};
		burstTransform_.scale_ = {size, size, 0.01f};
		burstTransform_.matWorld_ = MyMathUtility::MakeAffineMatrix(burstTransform_.scale_, burstTransform_.rotation_, burstTransform_.translation_);
		burstTransform_.TransferMatrix();
		burstColor_.SetColor(shot_.finisher ? Vector4{1.0f, 0.8f, 0.2f, 1.0f - progress}
			: Vector4{0.45f, 0.85f, 1.0f, 1.0f - progress});
		return;
	}
	for (size_t i = 0; i < kPieces; ++i)
	{
		WorldTransform& transform = transforms_[i];
		const float fraction = static_cast<float>(i) / static_cast<float>(kPieces - 1);
		if (shot_.comboStep == 2)
		{
			// ひねりの余韻を、発射方向を中心に回る短い弧で表す。
			const float angle = (-0.65f + fraction * 1.3f + progress * 0.5f);
			const float radius = 0.35f + progress * 0.3f;
			transform.translation_ = {origin_.x + (right.x * std::sin(angle) + direction_.x * std::cos(angle)) * radius,
				origin_.y + (fraction - 0.5f) * 0.25f,
				origin_.z + (right.z * std::sin(angle) + direction_.z * std::cos(angle)) * radius};
			transform.rotation_.y = yaw + angle;
			transform.scale_ = {0.09f * (1.0f - progress), 0.018f, 0.025f};
		}
		else
		{
			const float angle = fraction * 2.0f * std::numbers::pi_v<float>;
			const float radius = (shot_.finisher ? 0.12f + progress * 0.42f : 0.04f + progress * 0.18f);
			const float forward = progress * (shot_.finisher ? 0.7f : 0.35f);
			transform.translation_ = {origin_.x + right.x * std::cos(angle) * radius + direction_.x * forward,
				origin_.y + std::sin(angle) * radius,
				origin_.z + right.z * std::cos(angle) * radius + direction_.z * forward};
			transform.rotation_.y = yaw;
			transform.scale_ = {0.025f, 0.025f, (shot_.finisher ? 0.14f : 0.06f) * (1.0f - progress)};
		}
		colors_[i].SetColor(shot_.finisher ? Vector4{1.0f, 0.8f, 0.2f, 1.0f - progress}
			: Vector4{0.45f, 0.85f, 1.0f, 1.0f - progress});
		transform.matWorld_ = MyMathUtility::MakeAffineMatrix(transform.scale_, transform.rotation_, transform.translation_);
		transform.TransferMatrix();
	}
}

void BowShotEffect::Draw() const
{
	if (IsDead()) { return; }
	if (circles_.ringModel && shot_.comboStep != 2)
	{
		circles_.ringModel->Draw(burstTransform_, *camera_, &burstColor_);
		return;
	}
	for (size_t i = 0; i < kPieces; ++i) { model_->Draw(transforms_[i], *camera_, texture_, &colors_[i]); }
}
