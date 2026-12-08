#pragma once

// ラン中の強化倍率。ImGui・JSONの基礎値は変えず、攻撃が確定する瞬間だけ合成する。
struct WeaponModifiers {
	float damage = 1.0f;
	int extraArrows = 0;
	float axeArea = 1.0f;
	float comboRecovery = 1.0f; // 通常攻撃の後隙倍率。予備動作と入力受付規則は変えない。
	float chargeTime = 1.0f; // 長押し判定後、最大まで溜める区間だけに適用する。
	bool ricochet = false;
	bool axeSlash = false;
	bool insight = false;
};
