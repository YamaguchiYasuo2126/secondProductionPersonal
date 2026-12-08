#pragma once

#include "KamataEngine.h"

class Player;

// 固定角度を保ちながら、XZ 平面上でプレイヤーを追うカメラ。
class CameraController {
public:
	// オフセットから見下ろす角度を計算し、カメラを初期化する。
	void Initialize();
	// 追従対象を借りる。Reset と Update を呼ぶ前に登録する。
	void SetTarget(const Player* target) { target_ = target; }
	// 開始時やワープ時に対象の位置へ即座に合わせ、原点からの補間を防ぐ。
	void Reset();
	// 角度と高さを維持し、XZ だけを遅れて追従させる。
	void Update();
	// 命中の手応え用。追従座標へ蓄積しない短い描画上の揺れ。
	void StartShake(float amplitude, float duration);
	// 描画オブジェクトが共有するカメラを渡す。所有権は移さない。
	KamataEngine::Camera* GetCamera() { return &camera_; }

private:
	// 対象からカメラへの相対位置（ワールド単位）。高さと手前への距離を決める。
	static constexpr KamataEngine::Vector3 kTargetOffset = {0.0f, 12.0f, -9.0f};
	// 60FPS 時に目標との差を埋める割合。小さいほど追従が遅くなる。
	static constexpr float kInterpolationRate = 0.06f;

	// カメラ本体を所有する。対象は GameScene 所有で、このクラスでは解放しない。
	KamataEngine::Camera camera_;
	const Player* target_ = nullptr;
	KamataEngine::Vector3 shakeOffset_{};
	float shakeRemaining_ = 0.0f;
	float shakeDuration_ = 0.0f;
	float shakeAmplitude_ = 0.0f;
};
