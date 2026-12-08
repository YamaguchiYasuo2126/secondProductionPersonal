#pragma once

#include "BaseEnemy.h"
#include "BossBehavior.h"
#include "CircleArea.h"
#include <array>

// 仮モデルの石の番人。円形の叩きつけと、方向を固定した突進を交互に行う。
class BossEnemy final : public BaseEnemy {
public:
	void InitializeBoss(KamataEngine::Model* model, KamataEngine::Model* markerModel,
		KamataEngine::Camera* camera, const TopDownMap* map, const Player* player,
		const KamataEngine::Vector3& position, uint32_t whiteTexture, float maxHp, const CircleAssets& circles = {});
	void Update(float deltaSeconds) override;
	void Draw() const override;
	bool IsBoss() const override { return true; }
	bool TryAttackPlayer(Player& player) override;
	const BossBehavior& GetBehavior() const { return behavior_; }
	static constexpr float kSlamRadius = 3.4f;
private:
	BossBehavior behavior_;
	const Player* player_ = nullptr;
	const TopDownMap* terrain_ = nullptr;
	KamataEngine::Camera* drawCamera_ = nullptr;
	KamataEngine::Model* markerModel_ = nullptr;
	uint32_t whiteTexture_ = 0;
	std::array<KamataEngine::WorldTransform, 40> markers_;
	std::array<bool, 40> markerVisible_{};
	KamataEngine::ObjectColor markerColor_;
	KamataEngine::Vector3 attackOrigin_{};
	bool hitPlayer_ = false; // 1回の攻撃でHPを何度も減らさない。
	mutable CircleArea attackArea_;
	void UpdateMarkers();
};
