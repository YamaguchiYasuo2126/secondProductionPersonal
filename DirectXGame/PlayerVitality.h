#pragma once

#include "Health.h"

// HPと被弾無敵の計算。回避中はダメージを受けず、同時多段ヒットも防ぐ。
class PlayerVitality {
public:
	void Reset() { health_.Reset(100.0f); invincible_ = 0.0f; }
	void Update(float seconds) { invincible_ = (std::max)(0.0f, invincible_ - (std::max)(0.0f, seconds)); }
	bool TakeDamage(float damage, bool dodging)
	{
		if (dodging || invincible_ > 0.0f || health_.IsEmpty() || health_.ApplyDamage(damage) <= 0.0f) { return false; }
		invincible_ = 0.8f;
		return true;
	}
	void Heal(float amount) { health_.Heal(amount); }
	float Hp() const { return health_.Current(); }
	float MaxHp() const { return health_.Maximum(); }
	bool IsDead() const { return health_.IsEmpty(); }
	bool IsInvincible() const { return invincible_ > 0.0f; }
private:
	Health health_;
	float invincible_ = 0.0f;
};
