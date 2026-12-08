#pragma once

#include "Axe.h"
#include "Bow.h"

// 武器の種類。UIやPlayerでも同じ定義を使い、装備の実体はWeaponControllerだけが持つ。
enum class WeaponType { Bow, Axe };

// 武器の所有、装備・選択候補、攻撃の振り分けを管理する。キー番号と描画には依存しない。
class WeaponController {
public:
	struct Direction { float x = 0.0f; float z = 1.0f; };
	void Reset();
	void SetUpgradeModifiers(const WeaponModifiers& modifiers) { bow_.SetModifiers(modifiers); axe_.SetModifiers(modifiers); }
	void Update(float deltaSeconds, bool pressed, bool held, bool canAttack, Direction facing);
	// 中断では待ち時間を保持する。再開には攻撃ボタンを一度離して押し直す必要がある。
	void CancelAttack();
	const Bow& GetBow() const { return bow_; }
	const Axe& GetAxe() const { return axe_; }
	void SetBowAttackPower(const Bow::AttackPower& power) { bow_.SetAttackPower(power); }
	void SetAxeSettings(const Axe::Settings& settings) { axe_.SetSettings(settings); }
	WeaponType GetEquipped() const { return equipped_; }
	Direction GetAxeDirection() const { return axeDirection_; }
	bool LocksFacing() const { return equipped_ == WeaponType::Axe && axe_.IsAttacking(); }
	bool RegisterAxeHit(uint64_t enemyId) { return equipped_ == WeaponType::Axe && !selecting_ && axe_.RegisterHit(enemyId); }
	// Playerは通知を読んで反動を開始し、シーンは一度消費して矢を生成する。
	const std::optional<Bow::Shot>& PeekBowShot() const { return pendingShot_; }
	std::optional<Bow::Shot> ConsumeBowShot();
	std::optional<Axe::Shockwave> ConsumeAxeShockwave() { return axe_.ConsumeShockwave(); }
	std::optional<Axe::SlashAttack> ConsumeAxeSlash() { return axe_.ConsumeSlashAttack(); }

	// メニューを開いただけでは装備を変更しない。候補は確定時にだけ反映する。
	void BeginSelection();
	void PreviewSelection(WeaponType weapon);
	void ConfirmSelection();
	void CancelSelection();
	bool IsSelecting() const { return selecting_; }
	WeaponType GetPreview() const { return preview_; }
	// マウスの左右で選ぶ。中央付近の揺れでは候補を変えない。
	void PreviewFromPointer(float offsetX, float offsetY);

private:
	Bow bow_;
	Axe axe_;
	WeaponType equipped_ = WeaponType::Bow;
	WeaponType preview_ = WeaponType::Bow;
	bool selecting_ = false;
	bool requireAttackRelease_ = false; // メニュー中の押しっぱなしを攻撃に持ち込まない。
	Direction axeDirection_;
	std::optional<Bow::Shot> pendingShot_;
};
