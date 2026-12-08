#include "WeaponController.h"

#include <utility>

void WeaponController::Reset()
{
	SetUpgradeModifiers({}); // 新規ランでは強化を消し、基礎調整値はそのまま使う。
	bow_.Reset();
	axe_.Reset();
	equipped_ = preview_ = WeaponType::Bow;
	selecting_ = false;
	requireAttackRelease_ = false;
	axeDirection_ = {};
	pendingShot_.reset();
}

void WeaponController::CancelAttack()
{
	bow_.Update(0.0f, false, false, false);
	axe_.Cancel();
	pendingShot_.reset();
	requireAttackRelease_ = true;
}

void WeaponController::Update(float deltaSeconds, bool pressed, bool held, bool canAttack, Direction facing)
{
	pendingShot_.reset();
	// 選択中もスロー倍率適用済みの時間で回復・硬直を進め、攻撃の開始だけを禁止する。
	canAttack = canAttack && !selecting_;
	// メニュー中に離してあれば、閉じた直後の新しい押下も受け付ける。
	if (!held || pressed) { requireAttackRelease_ = false; }
	if (!canAttack) { requireAttackRelease_ = true; }
	const bool enabled = canAttack && !requireAttackRelease_;
	const bool usingBow = equipped_ == WeaponType::Bow;
	// 未装備の武器も更新し、各武器の待ち時間を継続する。
	bow_.Update(deltaSeconds, usingBow && enabled && pressed, usingBow && enabled && held, usingBow && enabled);
	axe_.Update(deltaSeconds, !usingBow && enabled && pressed, !usingBow && enabled && held, !usingBow && enabled);
	if (axe_.JustStarted()) { axeDirection_ = facing; }
	pendingShot_ = bow_.ConsumeShot();
}

std::optional<Bow::Shot> WeaponController::ConsumeBowShot()
{
	return std::exchange(pendingShot_, std::nullopt);
}

void WeaponController::BeginSelection()
{
	if (selecting_) { return; }
	CancelAttack();
	preview_ = equipped_;
	selecting_ = true;
}

void WeaponController::PreviewSelection(WeaponType weapon)
{
	if (selecting_ && (weapon == WeaponType::Bow || weapon == WeaponType::Axe)) { preview_ = weapon; }
}

void WeaponController::PreviewFromPointer(float offsetX, float offsetY)
{
	constexpr float kDeadZone = 45.0f;
	if (offsetX * offsetX + offsetY * offsetY <= kDeadZone * kDeadZone) { return; }
	// 上下の境界にも幅を持たせ、わずかなマウス移動で左右が行き来するのを防ぐ。
	if (offsetX < -12.0f) { PreviewSelection(WeaponType::Bow); }
	else if (offsetX > 12.0f) { PreviewSelection(WeaponType::Axe); }
}

void WeaponController::ConfirmSelection()
{
	if (!selecting_) { return; }
	equipped_ = preview_;
	selecting_ = false;
	CancelAttack();
}

void WeaponController::CancelSelection()
{
	if (!selecting_) { return; }
	preview_ = equipped_;
	selecting_ = false;
	CancelAttack();
}
