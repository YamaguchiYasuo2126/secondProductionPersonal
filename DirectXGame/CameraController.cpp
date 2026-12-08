#include "CameraController.h"

#include "GameTime.h"
#include "Player.h"

#include <cassert>
#include <cmath>

using namespace KamataEngine;

void CameraController::Initialize()
{
	// 高さと奥行きから俯角を求める。プレイヤーが旋回してもこの角度を保つ。
	camera_.rotation_ = {std::atan2(kTargetOffset.y, -kTargetOffset.z), 0.0f, 0.0f};
	camera_.Initialize();
}

void CameraController::Reset()
{
	assert(target_);
	shakeOffset_ = {};
	shakeRemaining_ = 0.0f;
	const Vector3& position = target_->GetWorldTransform().translation_;
	camera_.translation_ = {
		position.x + kTargetOffset.x,
		position.y + kTargetOffset.y,
		position.z + kTargetOffset.z};
	camera_.UpdateMatrix();
}

void CameraController::Update()
{
	assert(target_);
	// 前回の揺れを除いてから追従し、補間に振動を蓄積させない。
	camera_.translation_.x -= shakeOffset_.x;
	camera_.translation_.y -= shakeOffset_.y;
	shakeOffset_ = {};
	const Vector3& position = target_->GetWorldTransform().translation_;
	// 秒数に応じた補間率へ変換し、FPS による追従感の差を小さくする。
	const float rate = GameTime::GetLerpFactor(kInterpolationRate);
	camera_.translation_.x += (position.x + kTargetOffset.x - camera_.translation_.x) * rate;
	camera_.translation_.z += (position.z + kTargetOffset.z - camera_.translation_.z) * rate;
	if (shakeRemaining_ > 0.0f)
	{
		shakeRemaining_ = (std::max)(0.0f, shakeRemaining_ - GameTime::GetDeltaSeconds());
		const float elapsed = shakeDuration_ - shakeRemaining_;
		const float fade = shakeRemaining_ / shakeDuration_;
		shakeOffset_ = {std::sin(elapsed * 83.0f) * shakeAmplitude_ * fade,
			std::sin(elapsed * 111.0f) * shakeAmplitude_ * 0.6f * fade, 0.0f};
		camera_.translation_.x += shakeOffset_.x;
		camera_.translation_.y += shakeOffset_.y;
	}
	camera_.UpdateMatrix();
}

void CameraController::StartShake(float amplitude, float duration)
{
	if (amplitude <= 0.0f || duration <= 0.0f) { return; }
	if (shakeRemaining_ > 0.0f && amplitude < shakeAmplitude_) { return; }
	shakeAmplitude_ = amplitude;
	shakeDuration_ = duration;
	shakeRemaining_ = duration;
}
