#pragma once
#include "KamataEngine.h"
#include "EnemyShot.h"
#include <optional>

class TopDownMap;

// 敵用の直進弾。射程・地形・プレイヤーへの最初の接触で消える。
class EnemyProjectile {
public:
	EnemyProjectile(KamataEngine::Model* sphere, KamataEngine::Camera* camera, const TopDownMap* map,
		uint32_t whiteTexture, const EnemyShot& shot);
	// 戻り値は命中ダメージ。回避・被弾無敵の可否はPlayer側で判断する。
	std::optional<float> Update(float seconds, const KamataEngine::Vector3& previousPlayer, const KamataEngine::Vector3& player);
	void Draw() const;
	bool IsAlive() const { return alive_; }
private:
	EnemyShot shot_;
	KamataEngine::Model* sphere_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	const TopDownMap* map_ = nullptr;
	uint32_t whiteTexture_ = 0;
	KamataEngine::WorldTransform transform_;
	KamataEngine::ObjectColor color_;
	float traveled_ = 0.0f;
	bool alive_ = true;
	bool firstUpdate_ = true; // 新規弾が、誕生前のプレイヤー移動へ遡って当たるのを防ぐ。
	void UpdateMatrix();
};
