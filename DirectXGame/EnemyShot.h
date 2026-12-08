#pragma once
#include <math/Vector3.h>

// 敵が発射時に確定する弾の情報。発射後は発射元の寿命・旋回に依存しない。
struct EnemyShot {
	KamataEngine::Vector3 position{};
	KamataEngine::Vector3 direction{0, 0, 1};
	float speed = 8.0f;
	float range = 24.0f;
	float damage = 6.0f;
	float radius = 0.22f;
};
