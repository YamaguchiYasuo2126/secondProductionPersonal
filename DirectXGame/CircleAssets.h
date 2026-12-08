#pragma once
#include <cstdint>

namespace KamataEngine { class Model; }

// Sceneが所有する円モデル・塗り・輪郭テクスチャを各描画へ貸す。
struct CircleAssets {
	KamataEngine::Model* model = nullptr;
	KamataEngine::Model* ringModel = nullptr;
	uint32_t fillTexture = 0;
	uint32_t ringTexture = 0;
	// 両PNGの不透明部分は248/256。余白を補正し、見える円の半径を判定と一致させる。
	static constexpr float kTextureRadius = 248.0f / 256.0f;
	static constexpr float kCenterU = 127.0f / 256.0f;
	static constexpr float kCenterV = 0.5f;
};
