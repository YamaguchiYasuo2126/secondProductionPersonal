#pragma once

#include "KamataEngine.h"
#include <array>
#include <cstdint>

/// <summary>
/// 効果音の種類
/// </summary>
enum class SoundEffect : uint32_t
{
	kDecision,
	kEnemyDeath,
	kGoal,
	kJump,
	kPlayerAttack,
	kPlayerDamage,
	kPlayerDeath,
	kPlayerRespawn,
	kRingGet,
	kCheckpoint,
	kSwitch,
	kFountain,
	kStageSelect,
	kBowQuick,
	kBowTwist,
	kBowFinisher,
	kBowCharged,
	kCount,
};

/// <summary>
/// 効果音の読み込み・再生をまとめて管理するクラス
/// </summary>
class SoundManager
{
public:
	// シーンをまたいで共有する単一インスタンス。エンジン初期化後に利用する。
	static SoundManager* GetInstance();

	/// <summary>
	/// Resources/SE 内の効果音を読み込む
	/// </summary>
	void Initialize();

	/// <summary>
	/// 指定した効果音を一度だけ再生する
	/// </summary>
	// volume は音量倍率。Initialize 済みの効果音を重ねて再生できる。
	void PlaySE(SoundEffect soundEffect, float volume = 0.75f);

private:
	SoundManager() = default;
	~SoundManager() = default;
	SoundManager(const SoundManager&) = delete;
	SoundManager& operator=(const SoundManager&) = delete;

	// SoundEffect の列挙値を添字にした音声ハンドル。データ自体はエンジンが管理する。
	std::array<uint32_t, static_cast<size_t>(SoundEffect::kCount)> soundHandles_{};
	// シーン遷移時などに同じ音声ファイルを再読み込みしないためのフラグ。
	bool isInitialized_ = false;
};
