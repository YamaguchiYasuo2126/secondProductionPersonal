#pragma once

#include "Bow.h"
#include "CircleAssets.h"
#include "KamataEngine.h"
#include <array>

// 発射時の構えを強調する光。2段目は弧、3段目は前へ広がる短い破裂光。
class BowShotEffect {
public:
	BowShotEffect(KamataEngine::Model* boxModel, KamataEngine::Camera* camera, uint32_t texture,
		const KamataEngine::Vector3& position, const KamataEngine::Vector3& direction, const Bow::Shot& shot, const CircleAssets& circles = {});
	void Update(float deltaSeconds);
	void Draw() const; // Model::PreDraw/PostDraw の間で呼ぶ。
	bool IsDead() const { return elapsed_ >= duration_; }

private:
	static constexpr size_t kPieces = 8;
	KamataEngine::Model* model_;
	KamataEngine::Camera* camera_;
	uint32_t texture_;
	KamataEngine::Vector3 origin_;
	KamataEngine::Vector3 direction_;
	Bow::Shot shot_;
	CircleAssets circles_; // モデルはシーンから借りる。円形の発射光にringを使用する。
	KamataEngine::WorldTransform burstTransform_;
	KamataEngine::ObjectColor burstColor_;
	std::array<KamataEngine::WorldTransform, kPieces> transforms_;
	std::array<KamataEngine::ObjectColor, kPieces> colors_;
	float elapsed_ = 0.0f;
	float duration_ = 0.0f;
	void UpdateVisuals();
};
