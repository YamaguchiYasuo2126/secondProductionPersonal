#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>

// 60FPS時の既存パラメータを保ったまま、実時間とタイムスケールを共有する。
class GameTime final
{
public:
	// エンジン初期化後に一度呼び、時計とゲーム速度をリセットする。
	static void Initialize()
	{
		lastTime_ = Clock::now();
		deltaSeconds_ = kReferenceDeltaSeconds;
		timeScale_ = 1.0f;
		isFirstFrame_ = true;
	}

	// 毎フレームの先頭で経過秒数を確定し、全オブジェクトから同じ値を参照する。
	static void BeginFrame()
	{
		const Clock::time_point now = Clock::now();
		if (isFirstFrame_)
		{
			lastTime_ = now;
			deltaSeconds_ = kReferenceDeltaSeconds;
			isFirstFrame_ = false;
			return;
		}
		const float elapsed = std::chrono::duration<float>(now - lastTime_).count();
		lastTime_ = now;
		// デバッガ停止後などに大量の移動を一度に実行しない。
		deltaSeconds_ = std::clamp(elapsed, 0.0f, 0.1f);
	}

	// ゲーム時間の倍率。0 で停止、1 で通常速度、1 未満でスローになる。
	static void SetTimeScale(float timeScale) { timeScale_ = (std::max)(timeScale, 0.0f); }
	static float GetTimeScale() { return timeScale_; }
	// タイムスケールを反映した経過秒数。移動・待ち時間・演出の更新に使う。
	static float GetDeltaSeconds() { return deltaSeconds_ * timeScale_; }
	// ゲーム速度を反映しない経過秒数。ただし長時間停止後の上限補正は適用済み。
	static float GetUnscaledDeltaSeconds() { return deltaSeconds_; }
	// 経過秒数を60FPSのフレーム数相当に変換し、従来のパラメーターを利用する。
	static float GetDeltaFrames() { return GetDeltaSeconds() / kReferenceDeltaSeconds; }

	// 60FPS時の毎フレーム補間率を、可変フレームでも同じ応答にする。
	static float GetLerpFactor(float factorAt60Fps)
	{
		return 1.0f - std::pow(1.0f - factorAt60Fps, GetDeltaFrames());
	}

	// 0.9fなどの「1フレームごとの減衰率」を実時間に変換する。
	static float GetDampingFactor(float multiplierAt60Fps)
	{
		return std::pow(multiplierAt60Fps, GetDeltaFrames());
	}

private:
	// システム日時の変更に影響されない時計を使う。
	using Clock = std::chrono::steady_clock;
	static inline constexpr float kReferenceDeltaSeconds = 1.0f / 60.0f;
	static inline Clock::time_point lastTime_ = Clock::now();
	// 上限補正後の実経過秒数と、ゲーム内時間に適用する倍率。
	static inline float deltaSeconds_ = kReferenceDeltaSeconds;
	static inline float timeScale_ = 1.0f;
	// 初回は読み込み時間を移動量へ加えず、基準の1フレーム分だけ進める。
	static inline bool isFirstFrame_ = true;
};
