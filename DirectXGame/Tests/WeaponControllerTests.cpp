#include "../WeaponController.h"
#include <cassert>

namespace {
const WeaponController::Direction kForward = {0.0f, 1.0f};
void Select(WeaponController& weapons, WeaponType weapon)
{
	weapons.BeginSelection();
	weapons.PreviewSelection(weapon);
	weapons.ConfirmSelection();
}
}

int main()
{
	WeaponController weapons;
	weapons.Reset();
	assert(weapons.GetEquipped() == WeaponType::Bow && !weapons.IsSelecting());
	weapons.Update(0.3f, true, true, true, kForward);
	assert(weapons.GetBow().IsCharging());
	// 開くと溜めを中断し、選ぶだけでは装備を変更しない。
	weapons.BeginSelection();
	assert(weapons.IsSelecting() && !weapons.GetBow().IsCharging());
	weapons.PreviewSelection(WeaponType::Axe);
	assert(weapons.GetEquipped() == WeaponType::Bow);
	weapons.Update(10.0f, true, true, true, kForward);
	assert(!weapons.ConsumeBowShot());
	weapons.CancelSelection();
	assert(!weapons.IsSelecting() && weapons.GetEquipped() == WeaponType::Bow);
	weapons.Update(0.01f, false, false, true, kForward);
	assert(!weapons.ConsumeBowShot());
	// マウスの中央・上下の境界では候補を維持し、左右の区画で変更する。
	weapons.BeginSelection();
	weapons.PreviewFromPointer(10.0f, 0.0f);
	assert(weapons.GetPreview() == WeaponType::Bow);
	weapons.PreviewFromPointer(130.0f, 0.0f);
	assert(weapons.GetPreview() == WeaponType::Axe);
	weapons.PreviewFromPointer(-1.0f, -130.0f);
	assert(weapons.GetPreview() == WeaponType::Axe);
	weapons.PreviewFromPointer(-130.0f, 0.0f);
	assert(weapons.GetPreview() == WeaponType::Bow);
	weapons.PreviewSelection(WeaponType::Axe);
	weapons.ConfirmSelection();
	assert(weapons.GetEquipped() == WeaponType::Axe && !weapons.IsSelecting());
	// メニュー中からSPACEを保持しても振らず、離して押し直した時だけ振る。
	weapons.Update(0.01f, false, true, true, kForward);
	assert(!weapons.GetAxe().IsAttacking());
	weapons.Update(0.01f, false, false, true, kForward);
	weapons.Update(0.01f, true, true, true, {1.0f, 0.0f});
	assert(weapons.GetAxe().IsCharging());
	weapons.Update(0.01f, false, false, true, {1.0f, 0.0f});
	assert(weapons.GetAxe().JustStarted() && weapons.LocksFacing());
	weapons.Update(0.13f, true, true, true, kForward);
	assert(weapons.GetAxe().IsHitWindow() && weapons.GetAxeDirection().x == 1.0f);
	assert(weapons.RegisterAxeHit(1) && !weapons.RegisterAxeHit(1));
	weapons.BeginSelection();
	assert(!weapons.GetAxe().IsHitWindow() && !weapons.RegisterAxeHit(2));
	const float elapsed = weapons.GetAxe().GetElapsed();
	weapons.Update(0.02f, false, false, true, kForward);
	assert(weapons.GetAxe().GetElapsed() > elapsed && !weapons.GetAxe().IsHitWindow()); // 選択中も硬直は進む。
	weapons.CancelSelection();
	weapons.Update(0.01f, false, false, true, kForward);
	weapons.Update(0.01f, true, true, true, kForward);
	assert(!weapons.GetAxe().JustStarted()); // キャンセルで硬直を消さない。
	weapons.Update(Axe::kRecovery, false, false, true, kForward);
	weapons.Update(0.01f, true, true, true, kForward);
	weapons.Update(0.01f, false, false, true, kForward);
	assert(weapons.GetAxe().JustStarted());
	// 装備変更で発射間隔・調整値を初期化しない。
	weapons.Reset();
	Bow::AttackPower power;
	power.first = 18.0f;
	weapons.SetBowAttackPower(power);
	weapons.SetAxeSettings({42.0f, 1.25f});
	weapons.Update(0.01f, true, true, true, kForward);
	weapons.Update(0.01f, false, false, true, kForward);
	assert(weapons.PeekBowShot() && weapons.PeekBowShot()->damage == 18.0f);
	assert(weapons.ConsumeBowShot() && !weapons.ConsumeBowShot());
	Select(weapons, WeaponType::Axe);
	Select(weapons, WeaponType::Bow);
	weapons.Update(0.01f, false, false, true, kForward);
	weapons.Update(0.01f, true, true, true, kForward);
	assert(!weapons.GetBow().IsCharging()); // 待ち時間中の入力は拾わない。
	assert(weapons.GetBow().GetAttackPower().first == 18.0f);
	assert(weapons.GetAxe().GetSettings().damage == 42.0f && weapons.GetAxe().GetSettings().range == 1.25f);
	Select(weapons, WeaponType::Axe);
	weapons.Update(Bow::kShotInterval + 0.01f, false, false, true, kForward);
	assert(!weapons.ConsumeBowShot());
	// 回避などで中断した攻撃は、保持したまま再開しない。
	Select(weapons, WeaponType::Bow);
	// 閉じた後の新しい押下なら、待機フレームを挟まず受け付ける。
	weapons.Update(0.4f, true, true, true, kForward);
	assert(weapons.GetBow().IsCharging());
	weapons.Update(0.01f, false, true, false, kForward);
	weapons.Update(1.0f, false, true, true, kForward);
	weapons.Update(0.01f, false, false, true, kForward);
	assert(!weapons.GetBow().IsCharging() && !weapons.ConsumeBowShot());
}
