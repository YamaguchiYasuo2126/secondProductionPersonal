#pragma once

#include "KamataEngine.h"
#include "WeaponController.h"
#include "WeaponRingInput.h"
#include <memory>
#include <array>

// リングの入力と2D表示だけを担当する。武器の所持・確定・中断はWeaponControllerへ渡す。
class WeaponRingMenu {
public:
	void Initialize(uint32_t whiteTexture);
	// 開いている間と開閉フレームはtrueを返す。入力はゲーム内時間に依存せず毎フレーム処理する。
	bool Update(WeaponController& weapons, bool controlsEnabled);
	// 合成入力でも同じ処理を通せるようにし、コマンドから両方の案内表示を描画テストする。
	bool UpdateFromInput(WeaponController& weapons, const WeaponRingInput::Frame& input) { return ringInput_.Update(weapons, input); }
	void Draw(const WeaponController& weapons);

private:
	WeaponRingInput ringInput_; // 開閉・入力元・選択規則。実機を使わずにテストできる。
	std::unique_ptr<KamataEngine::Sprite> shape_;
	std::unique_ptr<KamataEngine::Sprite> label_;
	std::array<std::unique_ptr<KamataEngine::Sprite>, 2> halves_; // 円画像を左右で色分けする選択区画。
	std::unique_ptr<KamataEngine::Sprite> innerDisk_;
	std::unique_ptr<KamataEngine::Sprite> outerRing_;
	KamataEngine::Vector2 previousMouse_{};
	void DrawRectangle(float x, float y, float width, float height, float rotation, const KamataEngine::Vector4& color);
	void DrawLabel(int row, float x, float y);
	void DrawIcon(WeaponType weapon, float x, float y, float scale);
};
