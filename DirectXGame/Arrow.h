#pragma once

#include "KamataEngine.h"
#include "Bow.h"

#include <span>
#include <optional>
#include <array>
#include <unordered_set>

class BaseEnemy;
class TopDownMap;

// 発射時の方向へ飛び、敵・壁・床のないマス・マップ外に達すると消える矢。
class Arrow {
public:
	enum class HitType { Enemy, Wall };
	// 消える前の命中情報。enemy は敵命中時だけ設定し、所有権は持たない。
	struct Hit {
		HitType type;
		BaseEnemy* enemy;
		KamataEngine::Vector3 position;
		KamataEngine::Vector3 direction;
		bool finisher = false;
		float impactScale = 1.0f;
		float damage = 0.0f;
	};

	// direction は XZ 平面の単位ベクトル。モデル・カメラ・マップの所有権は持たない。
	Arrow(KamataEngine::Model* model, KamataEngine::Camera* camera, const TopDownMap* map,
		const KamataEngine::Vector3& position, const KamataEngine::Vector3& direction, const Bow::Shot& shot,
		KamataEngine::Model* trailModel = nullptr);

	// 最初の敵・壁の命中位置を通知する。射程切れや床なし・マップ外では通知しない。
	std::optional<Hit> Update(float deltaSeconds, std::span<BaseEnemy* const> enemies);
	// 飛行中の矢だけを描画する。消滅後の要素は GameScene が削除する。
	void Draw() const;
	// 飛行継続フラグ。命中・射程到達で false になる。
	bool IsAlive() const { return isAlive_; }

private:
	// 敵への命中判定に使う XZ 上の半径（ワールド単位）。
	static constexpr float kHitRadius = 0.15f;
	// arrow.objの先端はローカル+Y。通常矢を約1.05単位の長さに合わせる。
	static constexpr float kModelScaleFactor = 2.4f;
	static constexpr float kModelTipY = 1.068338f;
	// Bow が発射時に決めた性能をコピーし、飛行中は固定する。
	Bow::Shot shot_;
	KamataEngine::ObjectColor color_;
	// 飛行方向に沿う短い軌跡。演出専用で命中判定には使わない。
	std::array<KamataEngine::WorldTransform, 3> trailTransforms_;
	std::array<KamataEngine::ObjectColor, 3> trailColors_;

	// 以下のポインタは GameScene が所有するデータへの参照。
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Model* trailModel_ = nullptr; // 軌跡は専用のSphere。矢のOBJを小さく並べない。
	KamataEngine::Camera* camera_ = nullptr;
	const TopDownMap* map_ = nullptr;
	// 矢自身の描画位置・回転・拡大率。
	KamataEngine::WorldTransform worldTransform_;
	// 発射時に確定した進行方向。発射後はプレイヤーの旋回に追従しない。
	KamataEngine::Vector3 direction_{};
	// 発射位置から進んだ距離。プレイヤーが移動しても射程は変わらない。
	float traveledDistance_ = 0.0f;
	bool isAlive_ = true;
	std::unordered_set<uint64_t> hitEnemies_; // 跳弾で同じ敵へ戻らない。

	// 描画用ワールド行列の再計算と GPU への転送。
	void UpdateMatrix();
};
