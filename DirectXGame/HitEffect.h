#pragma once

#include "BaseEffect.h"
#include "KamataEngine.h"

#include <array>

// 矢の命中位置に一度だけ発生する短い演出。モデルとカメラは GameScene から借りる。
class HitEffect final : public BaseEffect {
public:
	enum class Type { Enemy, Wall };

	HitEffect(KamataEngine::Model* sphereModel, KamataEngine::Model* boxModel,
		KamataEngine::Camera* camera, uint32_t whiteTexture, Type type,
		const KamataEngine::Vector3& position, const KamataEngine::Vector3& direction, float intensity = 1.0f);
	// 発生位置を初期化する。direction_ は正規化された矢の進行方向。
	void Initialize(const KamataEngine::Vector3& position) override;
	void Update() override;
	// GameScene の Model::PreDraw/PostDraw の間で呼ぶ。
	void Draw() override;
	bool IsDead() const override { return elapsed_ >= duration_; }

private:
	static constexpr size_t kMaxParticles = 6;
	static constexpr float kEnemyDuration = 0.24f;
	static constexpr float kWallDuration = 0.18f;
	static constexpr float kFlashDuration = 0.08f;
	static constexpr float kGravity = 9.0f; // 破片にかける下向き加速度（ワールド単位/秒²）。
	struct Particle {
		KamataEngine::WorldTransform transform;
		KamataEngine::ObjectColor color;
		KamataEngine::Vector3 velocity{}; // 発生時の速度（ワールド単位/秒）。
		float size = 0.0f; // 初期の拡大率。寿命に合わせて縮小する。
	};

	// 共有モデルには SetAlpha を使わず、粒ごとの ObjectColor で透明度を変える。
	KamataEngine::Model* sphereModel_ = nullptr;
	KamataEngine::Model* boxModel_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	uint32_t whiteTexture_ = 0;
	Type type_;
	KamataEngine::Vector3 direction_{};
	KamataEngine::Vector3 origin_{};
	std::array<Particle, kMaxParticles> particles_;
	size_t particleCount_ = 0;
	KamataEngine::WorldTransform flashTransform_;
	KamataEngine::ObjectColor flashColor_;
	float elapsed_ = 0.0f; // 発生からの経過秒数。
	float duration_ = 0.0f;
	float intensity_ = 1.0f; // フィニッシュ命中時は粒・閃光の大きさを増やす。

	static void UpdateMatrix(KamataEngine::WorldTransform& transform);
};
