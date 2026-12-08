#pragma once

#include "KamataEngine.h"
#include "WeaponController.h"
#include "PlayerVitality.h"
#include "DodgeInsight.h"

class TopDownMap;

// XZ 平面を移動するプレイヤー。モデル・カメラ・マップの所有権は GameScene にある。
class Player {
public:
	// GameScene 所有のモデル・カメラ・マップを借り、開始位置と行動状態を初期化する。
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera,
		const TopDownMap* map, const KamataEngine::Vector3& position,
		KamataEngine::Model* bowModel, KamataEngine::Model* axeModel);
	// 入力、通常移動、回避を更新し、攻撃入力をWeaponControllerへ渡す。
	void Update(bool controlsEnabled = true, bool actionsEnabled = true); // リング中は移動だけ許可する。
	// モデルと回避中の表示色を描画する。
	void Draw();
	// 武器を切り替えたり姿勢を変更した直後に、入力・行動時間を進めず装備の見た目を同期する。
	void UpdateEquipmentVisuals();
	const KamataEngine::WorldTransform& GetAxeWorldTransform() const { return axeTransform_; }

	// 追従カメラ・敵の索敵・矢の発射位置が参照する現在の姿勢。
	const KamataEngine::WorldTransform& GetWorldTransform() const { return worldTransform_; }
	const KamataEngine::Vector3& GetPreviousPosition() const { return previousPosition_; }
	// 停止中も保持する向き。XZ 平面上の単位ベクトルを返す。
	KamataEngine::Vector3 GetFacingDirection() const { return {facingX_, 0.0f, facingZ_}; }
	WeaponController& GetWeapons() { return weapons_; }
	const WeaponController& GetWeapons() const { return weapons_; }

	// 回避しているかどうか
	bool IsDodging() const { return dodgeTimeRemaining_ > 0.0f; }
	bool TakeDamage(float damage);
	bool TryDodge(float x, float z); // 入力とコマンド検証で同じ回避開始処理を通す。
	void SetUpgradeModifiers(const WeaponModifiers& modifiers) { weapons_.SetUpgradeModifiers(modifiers); insight_.SetEnabled(modifiers.insight); }
	const DodgeInsight& GetInsight() const { return insight_; }
	void Heal(float amount) { vitality_.Heal(amount); }
	float GetHp() const { return vitality_.Hp(); }
	float GetMaxHp() const { return vitality_.MaxHp(); }
	bool IsDead() const { return vitality_.IsDead(); }
	// GPU資源を作り直さず、新規ランの位置・HP・行動・強化を初期状態へ戻す。
	void ResetForRun(const KamataEngine::Vector3& position);

private:

	// 通常移動速度の単位はワールド単位/秒。
	static constexpr float kMoveSpeed = 7.0f;

	// 回避速度（ワールド単位/秒）。
	static constexpr float kDodgeSpeed = 20.0f;
	// 回避継続時間と、次の回避までの待ち時間（秒）。
	static constexpr float kDodgeDuration = 0.22f;
	static constexpr float kDodgeCooldown = 0.75f;
	// axe.objの柄の下側を握る。モデルの+Yを前方へ寝かせ、同じ握りを支点に振る。
	static constexpr float kAxeModelScale = 0.45f;
	static constexpr float kAxeModelGripY = -0.497815f;

	// モデル・カメラ・マップは外部所有。Player では解放しない。
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	const TopDownMap* map_ = nullptr;
	// 位置・回転・拡大率と GPU に転送するワールド行列を所有する。
	KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Vector3 previousPosition_{}; // 高速な敵弾と、移動・回避中の相対移動判定に使う。
	// 構えと反動は描画専用姿勢へ加え、索敵・接触判定・矢の狙いは変えない。
	KamataEngine::WorldTransform visualTransform_;
	int shotMotionStep_ = 0;
	float shotMotionElapsed_ = 1.0f;
	// 制作済みの弓。握りが原点、+Yが上、+Zが前になるOBJを構えの姿勢へ追従させる。
	KamataEngine::Model* bowModel_ = nullptr;
	KamataEngine::WorldTransform bowTransform_;
	KamataEngine::ObjectColor bowColor_;
	// 制作済みaxe.obj。モデルの所有権はシーンにあり、axe.pngの材質をそのまま使用する。
	KamataEngine::Model* axeModel_ = nullptr;
	KamataEngine::WorldTransform axeTransform_;
	KamataEngine::ObjectColor axeColor_;
	// 通常時と回避中を見分けるための描画色。
	KamataEngine::ObjectColor color_;
	// 最後に向いた方向。回避開始時に dodgeDirection へ複写して回避中の方向を固定する。
	float facingX_ = 0.0f;
	float facingZ_ = 1.0f;
	float dodgeDirectionX_ = 0.0f;
	float dodgeDirectionZ_ = 1.0f;
	// 各行動の残り時間（秒）。ゼロになったら終了または再使用可能。
	float dodgeTimeRemaining_ = 0.0f;
	float dodgeCooldownRemaining_ = 0.0f;
	bool attackHeldLastFrame_ = false; // SPACEとゲームパッドXを併用したときの共通の押下履歴。
	// 武器の実体と装備状態はControllerに集約し、Playerは入力と姿勢を渡す。
	WeaponController weapons_;
	PlayerVitality vitality_;
	DodgeInsight insight_;

	// horizontal=true は X、false は Z。壁の手前まで移動して止める。
	void MoveAxis(float distance, bool horizontal);
	// 姿勢からワールド行列を作り、描画用定数バッファに転送する。
	void UpdateMatrix();
	void UpdateBowVisual();
	void UpdateAxeVisual();
};
