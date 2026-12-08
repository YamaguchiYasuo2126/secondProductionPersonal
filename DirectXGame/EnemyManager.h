#pragma once

#include "BaseEnemy.h"
#include "PhaseController.h"
#include "EnemyProjectile.h"
#include "CircleAssets.h"
#include <list>
#include <memory>
#include <vector>

class Player;
class TopDownMap;

// 敵の所有・生成・更新・削除をまとめる。フェーズのルールはPhaseControllerが担当する。
class EnemyManager {
public:
	// モデル・カメラ・地形・追跡対象は外部所有。Clearより先に破棄しないこと。
	void Initialize(KamataEngine::Model* walkModel, KamataEngine::Camera* camera,
		const TopDownMap* map, const Player* player, KamataEngine::Model* markerModel = nullptr,
		uint32_t whiteTexture = 0, KamataEngine::Model* projectileModel = nullptr, const CircleAssets& circles = {});
	void Clear();
	// Tiledの敵チップを配置候補として使い、現在位置の周囲で安全な床を探す。
	// 出現位置がなければfalseを返し、PhaseControllerへの成功通知を保留する。
	bool TrySpawn(const PhaseController::SpawnRequest& request, float baseHp);
	void Update(float deltaSeconds);
	void Draw() const;
	std::size_t GetAliveCount() const; // HP0は転倒演出が残っていても除外する。
	const std::vector<std::unique_ptr<BaseEnemy>>& GetEnemies() const { return enemies_; }
	std::vector<BaseEnemy*> GetTargets() const; // 所有権を渡さない、そのフレーム用の命中候補。
	void DefeatAll(); // ImGui・コマンドテスト用。まだ出現していない敵はスキップしない。
	bool ResolvePlayerAttacks(Player& player, float seconds); // 命中処理後に呼び、倒された敵の発射を取り消す。
	const BaseEnemy* GetBoss() const;
	std::size_t GetProjectileCount() const { return projectiles_.size(); }

private:
	std::vector<std::unique_ptr<BaseEnemy>> enemies_;
	std::list<EnemyProjectile> projectiles_; // 発射元が倒れても飛行を続け、全滅・再開始時には消す。
	KamataEngine::Model* walkModel_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	const TopDownMap* map_ = nullptr;
	const Player* player_ = nullptr;
	KamataEngine::Model* markerModel_ = nullptr;
	KamataEngine::Model* projectileModel_ = nullptr;
	uint32_t whiteTexture_ = 0;
	CircleAssets circles_;
};
