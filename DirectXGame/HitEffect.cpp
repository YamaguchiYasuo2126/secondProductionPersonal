#include "HitEffect.h"

#include "GameTime.h"
#include "MyMathUtility.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>
#include <random>

using namespace KamataEngine;

HitEffect::HitEffect(Model* sphereModel, Model* boxModel, Camera* camera,
	uint32_t whiteTexture, Type type, const Vector3& position, const Vector3& direction, float intensity)
	: sphereModel_(sphereModel), boxModel_(boxModel), camera_(camera), whiteTexture_(whiteTexture),
	  type_(type), direction_(direction), intensity_(intensity)
{
	assert(sphereModel && boxModel && camera);
	Initialize(position);
}

void HitEffect::Initialize(const Vector3& position)
{
	elapsed_ = 0.0f;
	duration_ = type_ == Type::Enemy ? kEnemyDuration : kWallDuration;
	particleCount_ = type_ == Type::Enemy ? kMaxParticles : 4;
	origin_ = position;
	// 壁の描画サイズは判定より少し大きいため、破片を矢が来た側へ出して埋没を防ぐ。
	if (type_ == Type::Wall)
	{
		origin_.x -= direction_.x * 0.35f;
		origin_.z -= direction_.z * 0.35f;
	}

	// 乱数エンジンを共有し、連続した命中でも粒の角度・速度に変化をつける。
	static std::mt19937 randomEngine(std::random_device{}());
	std::uniform_real_distribution<float> random(0.0f, 1.0f);
	const Vector3 side = {-direction_.z, 0.0f, direction_.x};
	for (size_t i = 0; i < particleCount_; ++i)
	{
		Particle& particle = particles_[i];
		particle.transform.Initialize();
		particle.color.Initialize();
		particle.transform.translation_ = origin_;
		particle.transform.rotation_ = {random(randomEngine) * 3.0f,
			random(randomEngine) * 3.0f, random(randomEngine) * 3.0f};
		particle.size = (type_ == Type::Enemy ? 0.07f : 0.055f) + random(randomEngine) * 0.025f;
		particle.size *= intensity_;
		particle.transform.scale_ = {particle.size, particle.size, particle.size};
		if (type_ == Type::Enemy)
		{
			// 円周を分けて散らし、粒が一方向に固まり過ぎないようにする。
			const float angle = (static_cast<float>(i) + random(randomEngine) * 0.6f) *
				(2.0f * std::numbers::pi_v<float> / static_cast<float>(particleCount_));
			const float speed = 2.5f + random(randomEngine) * 1.5f;
			particle.velocity = {std::cos(angle) * speed, 1.0f + random(randomEngine), std::sin(angle) * speed};
			particle.color.SetColor({1.0f, 0.8f, 0.25f, 1.0f});
		}
		else
		{
			// 壁の奥へ散らさず、矢の逆方向を中心とする扇状に飛ばす。
			const float lateral = (random(randomEngine) * 2.0f - 1.0f) * 2.5f;
			const float backward = 2.5f + random(randomEngine) * 1.5f;
			particle.velocity = {-direction_.x * backward + side.x * lateral,
				1.0f + random(randomEngine), -direction_.z * backward + side.z * lateral};
			particle.color.SetColor({0.85f, 0.8f, 0.65f, 1.0f});
		}
		UpdateMatrix(particle.transform);
	}
	flashTransform_.Initialize();
	flashTransform_.translation_ = origin_;
	flashTransform_.scale_ = {0.12f * intensity_, 0.12f * intensity_, 0.12f * intensity_};
	flashColor_.Initialize();
	flashColor_.SetColor({1.0f, 0.95f, 0.65f, 1.0f});
	UpdateMatrix(flashTransform_);
}

void HitEffect::Update()
{
	if (IsDead()) { return; }
	elapsed_ = (std::min)(duration_, elapsed_ + GameTime::GetDeltaSeconds());
	const float progress = elapsed_ / duration_;
	const float alpha = 1.0f - progress;
	for (size_t i = 0; i < particleCount_; ++i)
	{
		Particle& particle = particles_[i];
		// 初期位置から時刻で計算し、FPS によらず同じ軌道で散らす。
		particle.transform.translation_ = {origin_.x + particle.velocity.x * elapsed_,
			origin_.y + particle.velocity.y * elapsed_ - 0.5f * kGravity * elapsed_ * elapsed_,
			origin_.z + particle.velocity.z * elapsed_};
		const float size = particle.size * (1.0f - progress * 0.75f);
		particle.transform.scale_ = {size, size, size};
		if (type_ == Type::Enemy) { particle.color.SetColor({1.0f, 0.8f, 0.25f, alpha}); }
		else { particle.color.SetColor({0.85f, 0.8f, 0.65f, alpha}); }
		UpdateMatrix(particle.transform);
	}
	const float flashProgress = (std::min)(elapsed_ / kFlashDuration, 1.0f);
	const float flashSize = (0.12f + 0.25f * flashProgress) * intensity_;
	flashTransform_.scale_ = {flashSize, flashSize, flashSize};
	flashColor_.SetColor({1.0f, 0.95f, 0.65f, 1.0f - flashProgress});
	UpdateMatrix(flashTransform_);
}

void HitEffect::Draw()
{
	if (IsDead()) { return; }
	// Sphere の閃光は敵命中時だけ表示し、壁は Box の破片で表現する。
	if (type_ == Type::Enemy && elapsed_ < kFlashDuration)
	{
		sphereModel_->Draw(flashTransform_, *camera_, whiteTexture_, &flashColor_);
	}
	for (size_t i = 0; i < particleCount_; ++i)
	{
		boxModel_->Draw(particles_[i].transform, *camera_, whiteTexture_, &particles_[i].color);
	}
}

void HitEffect::UpdateMatrix(WorldTransform& transform)
{
	transform.matWorld_ = MyMathUtility::MakeAffineMatrix(transform.scale_, transform.rotation_, transform.translation_);
	transform.TransferMatrix();
}
