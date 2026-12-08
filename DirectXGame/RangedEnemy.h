#pragma once
#include "BaseEnemy.h"
#include "RangedEnemyAttack.h"
#include <array>

// 近接敵と混ぜる射撃役。射程まで接近し、射線を予告してから直進弾を撃つ。
class RangedEnemy final : public BaseEnemy {
public:
	void InitializeRangedEnemy(KamataEngine::Model* model, KamataEngine::Model* box,
		KamataEngine::Camera* camera, const TopDownMap* map, const Player* target,
		const KamataEngine::Vector3& position, uint32_t whiteTexture, float maxHp);
	void Update(float seconds) override;
	void Draw() const override;
	std::optional<EnemyShot> ConsumeShot() override;
	const RangedEnemyAttack& GetAttack() const { return attack_; }
private:
	RangedEnemyAttack attack_;
	const Player* target_ = nullptr;
	const TopDownMap* map_ = nullptr;
	KamataEngine::Model* body_ = nullptr;
	KamataEngine::Model* box_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	uint32_t whiteTexture_ = 0;
	std::optional<EnemyShot> pendingShot_;
	KamataEngine::ObjectColor bodyColor_;
	KamataEngine::ObjectColor borderColor_;
	KamataEngine::ObjectColor warningColor_;
	KamataEngine::ObjectColor badgeColor_;
	// 外側の縁・内側の進行ライン・頭上の識別マーク。
	std::array<KamataEngine::WorldTransform, 3> parts_;
	float warningLength_ = 0.0f;
	void UpdateVisuals();
};
