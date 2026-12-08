#pragma once

#include "BaseEnemy.h"
#include "WalkEnemyAttack.h"
#include "CircleArea.h"
#include <array>

class Player;

// プレイヤーを追跡し、予告した方向へ一振りする敵。
class WalkEnemy final : public BaseEnemy {
public:
	// モデルと地形を借り、地面の予告用Boxと攻撃シーケンスを初期化する。
	void InitializeWalkEnemy(KamataEngine::Model* model, KamataEngine::Model* markerModel,
		KamataEngine::Camera* camera, const TopDownMap* map, const Player* player,
		const KamataEngine::Vector3& position, uint32_t whiteTexture, float maxHp, const CircleAssets& circles = {});
	// GameScene 所有のプレイヤーを参照する。敵より先に対象を破棄しないこと。
	void SetTarget(const Player* target) { target_ = target; }
	// フェーズ戦用。索敵円から離れても追跡を続け、遠方で待機して進行を止めない。
	void SetAlwaysChase(bool enabled) { alwaysChase_ = enabled; }
	// 転倒処理を優先し、通常時だけ距離による索敵と直線追跡を行う。
	void Update(float deltaSeconds) override;
	void Draw() const override;
	bool TryAttackPlayer(Player& player) override;
	const WalkEnemyAttack& GetAttack() const { return attack_; }

private:
	// 追跡速度（ワールド単位/秒）。
	static constexpr float kWalkSpeed = 3.0f;
	// XZ 平面での索敵半径（タイル3マス分）。
	static constexpr float kDetectRange = 12.0f;
	// プレイヤーと重ならないための停止距離。
	static constexpr float kStopDistance = 0.95f;

	// 追跡対象。未設定なら待機する。
	const Player* target_ = nullptr;
	bool alwaysChase_ = false;
	WalkEnemyAttack attack_;
	bool hitPlayer_ = false;
	const TopDownMap* terrain_ = nullptr;
	KamataEngine::Camera* drawCamera_ = nullptr;
	KamataEngine::Model* markerModel_ = nullptr;
	uint32_t whiteTexture_ = 0;
	// 弧17点と、左右の境界線4点ずつで前方の扇形を描く。
	std::array<KamataEngine::WorldTransform, 25> markers_;
	std::array<bool, 25> markerVisible_{};
	KamataEngine::ObjectColor markerColor_;
	mutable CircleArea attackArea_;
	void UpdateMarkers();
};
