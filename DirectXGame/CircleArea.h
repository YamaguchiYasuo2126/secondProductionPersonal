#pragma once
#include "KamataEngine.h"
#include "CircleAssets.h"
#include "CircleGeometry.h"
#include <array>
#include <memory>
#include <numbers>

class TopDownMap;

// 地面の円・扇形。開けた床はcircle.obj、地形で遮られる場所は同じPNGの可視メッシュを使う。
class CircleArea {
public:
	void Initialize(const CircleAssets& assets, const TopDownMap* map);
	void SetShape(const KamataEngine::Vector3& center, float radius, float yaw = 0.0f,
		float halfAngle = std::numbers::pi_v<float>);
	bool IsAvailable() const { return assets_.model && assets_.ringModel; }
	// 固定した危険範囲を塗り＋輪郭で示し、progress（0～1）の内円で発生までの進行を示す。
	void Draw(KamataEngine::Camera& camera, const KamataEngine::Vector4& fill,
		const KamataEngine::Vector4& edge, float progress = -1.0f);
private:
	CircleAssets assets_;
	const TopDownMap* map_ = nullptr;
	std::array<std::unique_ptr<KamataEngine::Mesh>, 2> clippedMeshes_;
	std::vector<CircleGeometry::Point> cachedPerimeter_; // 開けた床を移動する同形の斬撃はGPUメッシュを再利用する。
	std::array<KamataEngine::WorldTransform, 3> transforms_;
	std::array<KamataEngine::ObjectColor, 3> colors_;
	KamataEngine::Vector3 center_{};
	float radius_ = -1.0f, yaw_ = 0.0f, halfAngle_ = 0.0f;
	bool original_ = false;
	void PrepareTransform(std::size_t index, float factor);
	void DrawLayer(std::size_t index, KamataEngine::Camera& camera);
};
