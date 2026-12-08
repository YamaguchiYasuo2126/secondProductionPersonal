#pragma once

#include "KamataEngine.h"
#include "Health.h"
#include "EnemyShot.h"
#include <cstdint>
#include <optional>

class TopDownMap;
class Player;

// XZ 平面上の敵に共通するモデル、向き、マップとの衝突処理。
class BaseEnemy {
public:
	// 派生した敵も BaseEnemy のポインタから安全に破棄できるようにする。
	virtual ~BaseEnemy() = default;

	// 外部所有の描画・マップ情報を借り、位置と初期方向を設定する。
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera,
		const TopDownMap* map, const KamataEngine::Vector3& position,
		const KamataEngine::Vector3& direction, float maxHp = 50.0f);
	// 各敵の行動を派生クラスで実装する。deltaSeconds の単位は秒。
	virtual void Update(float deltaSeconds) = 0;
	// 消滅済みでなければモデルを描画する。
	virtual void Draw() const;
	virtual bool IsBoss() const { return false; }
	// 敵ごとの攻撃判定。WalkEnemyとBossEnemyが共通のPlayer被弾処理へ接続する。
	virtual bool TryAttackPlayer(Player&) { return false; }
	virtual std::optional<EnemyShot> ConsumeShot() { return std::nullopt; }
	float GetHitRadius() const { return hitRadius_; }
	// 現在の描画姿勢。矢の命中判定にも使用する。
	const KamataEngine::WorldTransform& GetWorldTransform() const { return worldTransform_; }
	// フレーム開始時の位置。移動中の敵への連続衝突判定で使用する。
	const KamataEngine::Vector3& GetPreviousPosition() const { return previousPosition_; }
	// 矢を受ける円形判定の半径。地形に対する移動用半径とは別に調整する。
	static constexpr float kHitRadius = 0.55f;
	// 転倒開始後は追加の矢に当たらない。
	bool IsHittable() const { return !isDying_ && !isDead_; }
	// 転倒演出が終わり、EnemyManagerから削除してよいかを返す。
	bool IsDead() const { return isDead_; }
	// HPを減らし、ゼロになった時だけ転倒する。無効な被弾は false。
	bool TakeHit(float damage, const KamataEngine::Vector3& hitDirection = {}, float pushSpeed = 0.0f);
	float GetHp() const { return health_.Current(); }
	float GetMaxHp() const { return health_.Maximum(); }
	float GetLastDamage() const { return lastDamage_; } // 今後のダメージ数表示にも使用できる。
	uint64_t GetId() const { return id_; }

protected:
	float hitRadius_ = kHitRadius;
	float collisionRadius_ = 0.4f;
	// 派生クラスの更新開始時に呼び、移動前の位置を記録する。
	void BeginFrame();
	// 転倒中なら姿勢と消滅時間を更新して true を返す。通常行動より先に呼ぶ。
	bool UpdateDeath(float deltaSeconds);
	// 現在の方向へ指定距離（ワールド単位）だけ進み、地形に当たる直前で止まる。
	void MoveForward(float distance);
	// 姿勢をワールド行列へ反映し、描画用バッファへ転送する。
	void UpdateMatrix();

	KamataEngine::WorldTransform worldTransform_;
	// XZ 平面の正規化済み進行方向。追跡時は毎フレーム更新される。
	KamataEngine::Vector3 direction_{};

private:
	// 壁や床の端に対する移動判定の半径。
	static constexpr float kCollisionRadius = 0.4f;
	// 転倒にかける秒数と、被弾から削除までの秒数。
	static constexpr float kFallDuration = 0.35f;
	static constexpr float kRemoveAfter = 1.0f;

	// GameScene 所有のデータを借りる。敵の破棄時には解放しない。
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	const TopDownMap* map_ = nullptr;
	KamataEngine::Vector3 previousPosition_{};
	// 最初の被弾からの経過秒数。
	float deathElapsedSeconds_ = 0.0f;
	// 転倒演出中と、削除可能になった状態を区別する。
	bool isDying_ = false;
	bool isDead_ = false;
	KamataEngine::Vector3 deathPushDirection_{};
	float deathPushSpeed_ = 0.0f;
	Health health_;
	float lastDamage_ = 0.0f;
	uint64_t id_ = 0; // 再配置でアドレスが再利用されても、斧の命中済み判定と混同しない識別子。
	static inline uint64_t nextId_ = 0;
};
