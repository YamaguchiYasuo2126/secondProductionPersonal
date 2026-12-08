#pragma once

#include "KamataEngine.h"
#include "AxeShockwaveState.h"
#include "CircleArea.h"
#include <array>

class TopDownMap;

// circle/ringの面と輪郭、Boxの破片、Sphereの閃光で衝撃波を描く。判定と同じ半径を使う。
class AxeShockwave {
public:
	AxeShockwave(KamataEngine::Model* sphere, KamataEngine::Model* box, KamataEngine::Camera* camera,
		uint32_t texture, const TopDownMap* map, const KamataEngine::Vector3& center, const Axe::Shockwave& impact, const CircleAssets& circles = {});
	void Update(float seconds);
	void Draw();
	const KamataEngine::Vector3& Center() const { return center_; }
	AxeShockwaveState& State() { return state_; }
	bool IsDead() const { return state_.IsDead(); }

private:
	static constexpr size_t kRingParts = 48;
	static constexpr size_t kDebris = 12;
	KamataEngine::Model* sphere_ = nullptr;
	KamataEngine::Model* box_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	uint32_t texture_ = 0;
	const TopDownMap* map_ = nullptr;
	KamataEngine::Vector3 center_{};
	AxeShockwaveState state_;
	std::array<KamataEngine::WorldTransform, kRingParts> ring_;
	std::array<KamataEngine::WorldTransform, kDebris> debris_;
	KamataEngine::WorldTransform flash_;
	KamataEngine::ObjectColor ringColor_, debrisColor_, flashColor_;
	CircleArea circle_;
	void UpdateVisual();
	static void Transfer(KamataEngine::WorldTransform& transform);
};
