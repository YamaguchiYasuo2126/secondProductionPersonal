#include "AxeShockwave.h"
#include "MyMathUtility.h"
#include "TopDownMap.h"

#include <cassert>
#include <cmath>
#include <numbers>

using namespace KamataEngine;

AxeShockwave::AxeShockwave(Model* sphere, Model* box, Camera* camera, uint32_t texture,
	const TopDownMap* map, const Vector3& center, const Axe::Shockwave& impact, const CircleAssets& circles)
	: sphere_(sphere), box_(box), camera_(camera), texture_(texture), map_(map), center_(center), state_(impact)
{
	assert(sphere && box && camera && map);
	circle_.Initialize(circles, map);
	for (auto& part : ring_) { part.Initialize(); }
	for (auto& part : debris_) { part.Initialize(); }
	flash_.Initialize();
	ringColor_.Initialize(); debrisColor_.Initialize(); flashColor_.Initialize();
	UpdateVisual();
}

void AxeShockwave::Transfer(WorldTransform& transform)
{
	transform.matWorld_ = MyMathUtility::MakeAffineMatrix(transform.scale_, transform.rotation_, transform.translation_);
	transform.TransferMatrix();
}

void AxeShockwave::Update(float seconds)
{
	state_.Update(seconds);
	UpdateVisual();
}

void AxeShockwave::UpdateVisual()
{
	const float elapsed = state_.Elapsed();
	const float charge = state_.Impact().chargeRatio;
	const float fade = 1.0f - std::clamp(elapsed / AxeShockwaveState::kLifetime, 0.0f, 1.0f);
	const float radius = (std::max)(0.08f, state_.Radius());
	ringColor_.SetColor({1.0f, 0.65f + charge * 0.25f, 0.2f, fade});
	if (circle_.IsAvailable()) { circle_.SetShape({center_.x, center_.y + 0.05f, center_.z}, radius); }
	debrisColor_.SetColor({0.7f + charge * 0.2f, 0.42f, 0.14f, fade});
	for (size_t i = 0; i < ring_.size(); ++i)
	{
		const float angle = 2.0f * std::numbers::pi_v<float> * static_cast<float>(i) / kRingParts;
		auto& part = ring_[i];
		part.translation_ = {center_.x + std::cos(angle) * radius, center_.y + 0.06f, center_.z + std::sin(angle) * radius};
		part.rotation_ = {0.0f, -angle, 0.0f};
		part.scale_ = {0.035f + charge * 0.025f, 0.025f + charge * 0.035f, radius * 0.074f};
		Transfer(part);
	}
	for (size_t i = 0; i < debris_.size(); ++i)
	{
		const float angle = 2.0f * std::numbers::pi_v<float> * static_cast<float>(i) / kDebris;
		const float distance = elapsed * (2.0f + charge * 4.0f);
		auto& part = debris_[i];
		part.translation_ = {center_.x + std::cos(angle) * distance,
			center_.y + (std::max)(0.03f, elapsed * (2.5f + charge) - 7.0f * elapsed * elapsed),
			center_.z + std::sin(angle) * distance};
		part.rotation_ = {elapsed * 7.0f, angle, elapsed * 4.0f};
		const float size = (0.04f + charge * 0.05f) * fade;
		part.scale_ = {size, size, size};
		Transfer(part);
	}
	const float flash = (std::max)(0.0f, 1.0f - elapsed / 0.12f);
	const float size = (0.3f + charge * 0.5f) * flash;
	flash_.translation_ = {center_.x, center_.y + 0.12f, center_.z};
	flash_.scale_ = {size, size * 0.35f, size};
	flashColor_.SetColor({1.0f, 0.95f, 0.65f, flash});
	Transfer(flash_);
}

void AxeShockwave::Draw()
{
	// 判定と同じ地形遮断を描画にも使い、壁を越えた床に円周や破片を表示しない。
	const auto visible = [this](const Vector3& position) {
		return !map_->SegmentHitsSolid(center_.x, center_.z, position.x, position.z);
	};
	if (circle_.IsAvailable())
	{
		const auto edge = ringColor_.GetColor();
		circle_.Draw(*camera_, {edge.x, edge.y, edge.z, edge.w * 0.07f}, edge);
	}
	else { for (auto& part : ring_) { if (visible(part.translation_)) { box_->Draw(part, *camera_, texture_, &ringColor_); } } }
	for (auto& part : debris_) { if (visible(part.translation_)) { box_->Draw(part, *camera_, texture_, &debrisColor_); } }
	if (state_.Elapsed() < 0.12f) { sphere_->Draw(flash_, *camera_, texture_, &flashColor_); }
}
