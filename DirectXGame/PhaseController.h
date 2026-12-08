#pragma once

#include <cstddef>
#include <optional>
#include <vector>

// 敵や描画を所有せず、出現予定と全滅によるフェーズ進行だけを管理する。
// 通常戦2回→ボス→強化試遊の通常戦。報酬があるフェーズは選択確定を待つ。
class PhaseController {
public:
	enum class State { Preparing, Battle, Reward, Intermission, Complete };
	enum class SpawnPattern { Front, Sides, Surround };
	enum class EnemyKind { Walk, Boss, Ranged };
	struct Definition {
		std::size_t enemyCount = 3; // このフェーズで出現させる総数。
		float spawnInterval = 0.55f; // 出現間隔（ゲーム内秒）。リング中は一緒に遅くなる。
		std::size_t maxAlive = 3; // 同時に生存できる上限。転倒中の敵は含めない。
		float hpMultiplier = 1.0f; // ImGuiで設定した基準HPへの倍率。
		SpawnPattern pattern = SpawnPattern::Front;
		EnemyKind kind = EnemyKind::Walk;
		// 混成戦ではこの順番を繰り返す。空ならkindだけを出す。
		std::vector<EnemyKind> enemyCycle{};
		bool reward = true; // 試遊の最終フェーズは強化画面を挟まずクリアする。
	};
	struct SpawnRequest {
		std::size_t phaseIndex;
		std::size_t spawnIndex;
		float hpMultiplier;
		SpawnPattern pattern;
		EnemyKind kind = EnemyKind::Walk;
	};

	static std::vector<Definition> DefaultDefinitions();
	// 開始待ち0.8秒、報酬の確定後は0.8秒で次へ進む。
	void Reset(std::vector<Definition> definitions = DefaultDefinitions());
	void Update(float deltaSeconds, std::size_t aliveCount);
	// 生成に成功するまで同じ依頼を保持する。生成失敗で敵数を消費しない。
	std::optional<SpawnRequest> GetSpawnRequest() const { return pending_; }
	void NotifySpawned();
	// 全滅直後の転倒演出を待ってから選択を開き、確定するまで次へ進まない。
	bool IsRewardReady() const { return state_ == State::Reward && timer_ <= 0.0f && definitions_[phaseIndex_].reward; }
	bool CompleteReward();
	bool IsBossPhase() const { return !definitions_.empty() && definitions_[phaseIndex_].kind == EnemyKind::Boss; }
	State GetState() const { return state_; }
	std::size_t GetPhaseIndex() const { return phaseIndex_; } // 0始まり。
	std::size_t GetPhaseCount() const { return definitions_.size(); }
	std::size_t GetRemainingSpawnCount() const;
	float GetWaitRemaining() const { return timer_; }

private:
	std::vector<Definition> definitions_;
	State state_ = State::Complete;
	std::size_t phaseIndex_ = 0;
	std::size_t spawned_ = 0; // 成功した生成だけを数える。
	float timer_ = 0.0f;
	std::optional<SpawnRequest> pending_;
};
