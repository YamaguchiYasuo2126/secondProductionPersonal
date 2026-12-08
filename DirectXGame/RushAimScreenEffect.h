#pragma once

#include "KamataEngine.h"
#include <d3d12.h>
#include <wrl.h>

// 見切り成功時の画面演出。既存のクラス名は保ち、フェードと実時間の進行をここで管理する。
class RushAimScreenEffect final {
public:
	bool Initialize();
	void Reset(); // 敗北・報酬・再挑戦へ演出を持ち越さない。
	// centerUvはカメラで投影したプレイヤー位置。リングの時間倍率を掛けずに更新する。
	void Update(bool insightActive, float unscaledSeconds, const KamataEngine::Vector2& centerUv);
	void Draw() const; // 3D描画後、HUDのSprite::PreDrawより前に呼ぶ。
	bool IsVisible() const { return strength_ > 0.001f; }
	float GetStrength() const { return strength_; }
	float GetElapsedSeconds() const { return elapsedSeconds_; }

private:
	static constexpr float kFadeInSeconds = 0.035f;
	static constexpr float kFadeOutSeconds = 0.1f;
	float strength_ = 0.0f;
	float elapsedSeconds_ = 0.0f;
	bool wasActive_ = false;
	KamataEngine::Vector2 centerUv_{0.5f, 0.5f};
	void Draw(float strength, float elapsedSeconds, const KamataEngine::Vector2& centerUv) const;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;
};
