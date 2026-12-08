#include "Player.h"

#include "GameTime.h"
#include "GamePadInput.h"
#include "MyMathUtility.h"
#include "TopDownMap.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <numbers>

using namespace KamataEngine;

void Player::Initialize(Model* model, Camera* camera, const TopDownMap* map,
	const Vector3& position, Model* bowModel, Model* axeModel)
{
	assert(model && camera && map && bowModel && axeModel);
	model_ = model;
	camera_ = camera;
	map_ = map;
	bowModel_ = bowModel;
	axeModel_ = axeModel;
	bowTransform_.Initialize();
	axeTransform_.Initialize();
	axeColor_.Initialize();
	axeColor_.SetColor({1, 1, 1, 1});
	bowColor_.Initialize();
	bowColor_.SetColor({1.0f, 1.0f, 1.0f, 1.0f}); // 通常時は制作済みのbow.pngの色をそのまま表示する。
	// 再初期化でも向き・待ち時間・発射要求を持ち越さない。
	facingX_ = 0.0f;
	facingZ_ = 1.0f;
	dodgeDirectionX_ = 0.0f;
	dodgeDirectionZ_ = 1.0f;
	dodgeTimeRemaining_ = 0.0f;
	dodgeCooldownRemaining_ = 0.0f;
	attackHeldLastFrame_ = false;
	weapons_.Reset();
	vitality_.Reset();
	insight_.Reset();
	shotMotionStep_ = 0;
	shotMotionElapsed_ = 1.0f;
	color_.Initialize();
	color_.SetColor({1.0f, 1.0f, 1.0f, 1.0f});
	worldTransform_.Initialize();
	visualTransform_.Initialize();
	worldTransform_.translation_ = position;
	previousPosition_ = position;
	UpdateMatrix();
}

void Player::MoveAxis(float distance, bool horizontal)
{
	if (distance == 0.0f)
	{
		return;
	}

	// 回避中も壁や床のないマスを飛び越えないよう、移動量を分割する。
	constexpr float kMaxStep = TopDownMap::kTileSize * 0.25f;
	const int32_t steps = (std::max)(1, static_cast<int32_t>(std::ceil(std::abs(distance) / kMaxStep)));
	const float stepDistance = distance / steps;
	for (int32_t step = 0; step < steps; ++step)
	{
		float& coordinate = horizontal ? worldTransform_.translation_.x : worldTransform_.translation_.z;
		const float start = coordinate;
		const auto isBlocked = [this, horizontal, start, stepDistance](float ratio)
		{
			const float x = horizontal ? start + stepDistance * ratio : worldTransform_.translation_.x;
			const float z = horizontal ? worldTransform_.translation_.z : start + stepDistance * ratio;
			return map_->CollidesWithWall(x, z);
		};

		if (!isBlocked(1.0f))
		{
			coordinate = start + stepDistance;
			continue;
		}

		// 壁に当たったときは接触する手前まで移動する。
		float freeRatio = 0.0f;
		float blockedRatio = 1.0f;
		for (int32_t i = 0; i < 10; ++i)
		{
			const float middle = (freeRatio + blockedRatio) * 0.5f;
			if (isBlocked(middle))
			{
				blockedRatio = middle;
			}
			else
			{
				freeRatio = middle;
			}
		}
		coordinate = start + stepDistance * freeRatio;
		break;
	}
}

void Player::Update(bool controlsEnabled, bool actionsEnabled)
{
	previousPosition_ = worldTransform_.translation_;
	vitality_.Update(GameTime::GetDeltaSeconds());
	insight_.Update(GameTime::GetDeltaSeconds(), GameTime::GetUnscaledDeltaSeconds());
	controlsEnabled = controlsEnabled && !IsDead();
	actionsEnabled = actionsEnabled && !IsDead();
	const Bow& bow = weapons_.GetBow();
	const Axe& axe = weapons_.GetAxe();
	const bool wasDodging = IsDodging();
	Input* input = Input::GetInstance();
	const GamePadInput::Frame& pad = GamePadInput::GetFrame();
	const bool keyboardAttackHeld = input->PushKey(DIK_SPACE);
	const auto attack = GamePadInput::CombineAttack(input->TriggerKey(DIK_SPACE), keyboardAttackHeld, pad, attackHeldLastFrame_);
	attackHeldLastFrame_ = attack.held;
	// 押下状態を -1 / 0 / +1 の移動入力へ変換する。W は +Z、D は +X。
	const int32_t horizontal = controlsEnabled ?
		static_cast<int32_t>(input->PushKey(DIK_D) || input->PushKey(DIK_RIGHT)) -
		static_cast<int32_t>(input->PushKey(DIK_A) || input->PushKey(DIK_LEFT)) : 0;
	const int32_t vertical = controlsEnabled ?
		static_cast<int32_t>(input->PushKey(DIK_W) || input->PushKey(DIK_UP)) -
		static_cast<int32_t>(input->PushKey(DIK_S) || input->PushKey(DIK_DOWN)) : 0;
	// キーボードの方向入力があれば優先し、なければ左スティックの方向と強さを使う。
	float moveX = controlsEnabled ? pad.movement.x : 0.0f;
	float moveZ = controlsEnabled ? pad.movement.y : 0.0f;
	if (horizontal != 0 || vertical != 0)
	{
		const float inverseLength = 1.0f / std::sqrt(static_cast<float>(horizontal * horizontal + vertical * vertical));
		moveX = horizontal * inverseLength;
		moveZ = vertical * inverseLength;
	}
	const float movementLength = std::sqrt(moveX * moveX + moveZ * moveZ);
	const bool hasMovement = movementLength > 0.0f;
	const float deltaSeconds = GameTime::GetDeltaSeconds();
	shotMotionElapsed_ += deltaSeconds;
	// 待ち時間はフレーム数ではなく秒数で減らし、FPS による間隔の変化を防ぐ。
	dodgeCooldownRemaining_ = (std::max)(0.0f, dodgeCooldownRemaining_ - deltaSeconds);

	float directionX = facingX_;
	float directionZ = facingZ_;
	if (hasMovement)
	{
		// 向きと回避方向だけを単位化する。通常の歩行にはスティックの強さを残す。
		directionX = moveX / movementLength;
		directionZ = moveZ / movementLength;
	}

	if (controlsEnabled && actionsEnabled && !IsDodging() && (input->TriggerKey(DIK_LSHIFT) || pad.dodgePressed) && dodgeCooldownRemaining_ <= 0.0f)
	{
		TryDodge(directionX, directionZ);
	}

	if (IsDodging())
	{
		// 回避が終了するフレームは、残り時間分だけ移動する。
		const float moveSeconds = (std::min)(deltaSeconds, dodgeTimeRemaining_);
		const float distance = kDodgeSpeed * moveSeconds;
		MoveAxis(dodgeDirectionX_ * distance, true);
		MoveAxis(dodgeDirectionZ_ * distance, false);
		dodgeTimeRemaining_ -= moveSeconds;
		color_.SetColor({0.65f, 0.90f, 1.0f, 1.0f});
	}
	else
	{
		if (hasMovement)
		{
			// 斧を振っている間も移動はできるが、攻撃方向は振り始めの向きに固定する。
			if (!weapons_.LocksFacing() || !actionsEnabled)
			{
				facingX_ = directionX;
				facingZ_ = directionZ;
				worldTransform_.rotation_.y = std::atan2(directionX, directionZ);
			}
			const float distance = kMoveSpeed * deltaSeconds;
			// X と Z を別々に解決し、片側が壁に当たってももう片側へ移動できるようにする。
			MoveAxis(moveX * distance, true);
			MoveAxis(moveZ * distance, false);
		}
		color_.SetColor({1.0f, 1.0f, 1.0f, 1.0f});
	}
	// 短押しも長押しも離した瞬間に発射する。回避したフレームは溜めを取り消す。
	// 切断時の「Xが離れた」は発射にしない。SPACE保持中ならそちらを継続する。
	const bool canAttack = controlsEnabled && actionsEnabled && !wasDodging && !IsDodging() && !(pad.disconnected && !keyboardAttackHeld);
	weapons_.Update(deltaSeconds, attack.pressed, attack.held,
		canAttack, {facingX_, facingZ_});
	// 発射が確定した瞬間に反動を開始し、シーンへ渡す通知を保存する。
	if (const auto& shot = weapons_.PeekBowShot())
	{
		shotMotionStep_ = shot->comboStep;
		shotMotionElapsed_ = 0.0f;
	}
	if (wasDodging || IsDodging() || !actionsEnabled) { shotMotionElapsed_ = 1.0f; }
	if (weapons_.GetEquipped() == WeaponType::Axe && axe.IsCharging())
	{
		const float charge = axe.GetChargeRatio();
		color_.SetColor({1.0f, 1.0f - charge * 0.25f, 1.0f - charge * 0.7f, 1.0f});
	}
	else if (weapons_.GetEquipped() == WeaponType::Axe && axe.IsAttacking() && axe.GetAttackComboStep() == 3 && !IsDodging())
	{
		color_.SetColor({1.0f, 0.9f, 0.65f, 1.0f});
	}
	else if (bow.IsCharging())
	{
		const float charge = bow.GetChargeRatio();
		color_.SetColor({1.0f, 1.0f - charge * 0.2f, 1.0f - charge * 0.7f, 1.0f});
	}
	else if (bow.IsWindingUp() || (shotMotionStep_ == 3 && shotMotionElapsed_ < Bow::kFinisherRecovery))
	{
		color_.SetColor({1.0f, 0.85f, 0.5f, 1.0f});
	}
	if (vitality_.IsInvincible()) { color_.SetColor({1.0f, 0.4f, 0.4f, 1.0f}); }
	if (insight_.IsActive()) { color_.SetColor({0.3f, 1.0f, 0.95f, 1.0f}); }
	if (IsDead()) { color_.SetColor({0.4f, 0.4f, 0.4f, 1.0f}); }
	UpdateMatrix();
}

bool Player::TakeDamage(float damage)
{
	// この窓口へ来るのは敵の範囲・地形・弾との接触を通過した攻撃だけ。
	if (damage > 0 && !IsDead() && IsDodging()) { insight_.AvoidAttack(); }
	if (!vitality_.TakeDamage(damage, IsDodging())) { return false; }
	weapons_.CancelAttack();
	color_.SetColor({1.0f, 0.4f, 0.4f, 1.0f});
	return true;
}

bool Player::TryDodge(float x, float z)
{
	const float length = std::hypot(x, z);
	if (IsDead() || IsDodging() || dodgeCooldownRemaining_ > 0 || length <= 0.001f) { return false; }
	dodgeDirectionX_ = facingX_ = x / length;
	dodgeDirectionZ_ = facingZ_ = z / length;
	dodgeTimeRemaining_ = kDodgeDuration;
	dodgeCooldownRemaining_ = kDodgeCooldown;
	worldTransform_.rotation_.y = std::atan2(facingX_, facingZ_);
	insight_.BeginDodge();
	return true;
}

void Player::ResetForRun(const Vector3& position)
{
	vitality_.Reset();
	insight_.Reset();
	weapons_.Reset();
	dodgeTimeRemaining_ = dodgeCooldownRemaining_ = 0.0f;
	attackHeldLastFrame_ = false;
	shotMotionElapsed_ = 1.0f;
	facingX_ = 0.0f;
	facingZ_ = 1.0f;
	worldTransform_.translation_ = position;
	previousPosition_ = position;
	worldTransform_.rotation_ = {};
	color_.SetColor({1, 1, 1, 1});
	UpdateMatrix();
}

void Player::UpdateMatrix()
{
	const Bow& bow = weapons_.GetBow();
	const Axe& axe = weapons_.GetAxe();
	const WeaponType weaponType = weapons_.GetEquipped();
	worldTransform_.matWorld_ = MyMathUtility::MakeAffineMatrix(
		worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();

	visualTransform_.translation_ = worldTransform_.translation_;
	visualTransform_.rotation_ = worldTransform_.rotation_;
	visualTransform_.scale_ = worldTransform_.scale_;
	float backward = 0.0f;
	if (weaponType == WeaponType::Axe && axe.IsCharging() && !IsDodging())
	{
		visualTransform_.rotation_.x -= 0.08f + axe.GetChargeRatio() * 0.12f;
		backward = 0.04f * axe.GetChargeRatio();
	}
	else if (weaponType == WeaponType::Axe && axe.IsAttacking() && !IsDodging())
	{
		if (axe.IsChargedAttack())
		{
			const float progress = std::clamp(axe.GetElapsed() / axe.GetWindup(), 0.0f, 1.0f);
			const float recovery = 1.0f - std::clamp((axe.GetElapsed() - axe.GetWindup() - Axe::kActive) / axe.GetRecovery(), 0.0f, 1.0f);
			visualTransform_.rotation_.x += (-0.15f + progress * 0.5f) * recovery;
			visualTransform_.translation_.y -= 0.08f * progress * recovery;
		}
		else
		{
			// 肩のひねりは見た目だけに加え、命中判定の扇は回転させない。
			const float progress = std::clamp((axe.GetElapsed() - axe.GetWindup()) / Axe::kActive, 0.0f, 1.0f);
			const float recovery = 1.0f - std::clamp((axe.GetElapsed() - axe.GetWindup() - Axe::kActive) / axe.GetRecovery(), 0.0f, 1.0f);
			const float direction = axe.GetAttackComboStep() == 2 ? -1.0f : 1.0f;
			visualTransform_.rotation_.y += (-0.45f + progress * 0.9f) * direction * recovery;
			if (axe.GetAttackComboStep() == 3)
			{
				visualTransform_.rotation_.x += 0.2f * progress * recovery;
				visualTransform_.rotation_.z += 0.15f * (1.0f - progress) * recovery;
			}
		}
	}
	else if (weaponType == WeaponType::Bow && (bow.IsCharging() || bow.IsWindingUp()))
	{
		const int preparingStep = bow.GetPreparingStep();
		const float draw = bow.IsWindingUp() ? 0.5f + 0.5f * bow.GetWindupRatio() : bow.GetChargeRatio();
		// 仮モデル全体を使ってひねりと引きを表現する。足元の論理座標は固定する。
		visualTransform_.rotation_.y += preparingStep == 2 ? 0.55f : -0.2f - draw * 0.25f;
		visualTransform_.rotation_.x -= 0.08f + draw * 0.12f;
		visualTransform_.rotation_.z += preparingStep == 2 ? 0.12f : 0.0f;
		backward = 0.03f + draw * 0.05f;
	}
	else if (weaponType == WeaponType::Bow && !IsDodging())
	{
		const float duration = shotMotionStep_ == 3 ? Bow::kFinisherRecovery : Bow::kShotInterval;
		const float remaining = 1.0f - (std::min)(shotMotionElapsed_ / duration, 1.0f);
		const float recoil = remaining * remaining;
		visualTransform_.rotation_.x -= (shotMotionStep_ == 3 ? 0.32f : 0.12f) * recoil;
		visualTransform_.rotation_.y += (shotMotionStep_ == 2 ? -0.45f : 0.08f) * recoil;
		visualTransform_.rotation_.z -= (shotMotionStep_ == 2 ? 0.2f : 0.0f) * recoil;
		backward = (shotMotionStep_ == 3 ? 0.18f : 0.07f) * recoil;
	}
	visualTransform_.translation_.x -= facingX_ * backward;
	visualTransform_.translation_.z -= facingZ_ * backward;
	visualTransform_.matWorld_ = MyMathUtility::MakeAffineMatrix(
		visualTransform_.scale_, visualTransform_.rotation_, visualTransform_.translation_);
	visualTransform_.TransferMatrix();
	UpdateEquipmentVisuals();
}

void Player::UpdateEquipmentVisuals()
{
	UpdateBowVisual();
	UpdateAxeVisual();
}

void Player::UpdateAxeVisual()
{
	const Axe& axe = weapons_.GetAxe();
	// 待機時は脇に持ち、予備動作で引いてから前方110度を横へ薙ぐ。
	float angle = 0.45f;
	float pitch = 0.0f;
	constexpr float pivotY = 0.3f; // 新モデルの刃は柄から下へ伸びるため、着地時も握りを下げない。
	if (axe.IsCharging() && !IsDodging())
	{
		angle = 0.45f * (1.0f - axe.GetRaiseRatio());
		pitch = (-1.2f - axe.GetChargeRatio() * 0.65f) * axe.GetRaiseRatio();
	}
	else if (axe.IsAttacking() && axe.IsChargedAttack() && !IsDodging())
	{
		const float elapsed = axe.GetElapsed();
		const float swing = std::clamp(elapsed / axe.GetWindup(), 0.0f, 1.0f);
		const float down = swing * swing; // 振り下ろし終盤で加速させる。
		const float raised = -1.2f - axe.GetAttackChargeRatio() * 0.65f;
		pitch = raised + (0.15f - raised) * down;
		const float recovery = std::clamp((elapsed - axe.GetWindup() - Axe::kActive) / axe.GetRecovery(), 0.0f, 1.0f);
		pitch *= 1.0f - recovery;
		angle = 0.45f * recovery;
	}
	else if (axe.IsAttacking() && !IsDodging())
	{
		const float elapsed = axe.GetElapsed();
		const float direction = axe.GetAttackComboStep() == 2 ? -1.0f : 1.0f;
		const float start = -0.96f * direction, end = 0.96f * direction;
		if (elapsed < axe.GetWindup())
		{
			const float progress = elapsed / axe.GetWindup();
			angle = 0.45f + (start - 0.45f) * progress;
			if (axe.GetAttackComboStep() == 3) { pitch = -0.8f * progress; }
		}
		else if (elapsed < axe.GetWindup() + Axe::kActive)
		{
			const float progress = (elapsed - axe.GetWindup()) / Axe::kActive;
			angle = start + (end - start) * progress;
			if (axe.GetAttackComboStep() == 3) { pitch = -0.8f + 1.05f * progress; }
		}
		else
		{
			const float recovery = std::clamp((elapsed - axe.GetWindup() - Axe::kActive) / axe.GetRecovery(), 0.0f, 1.0f);
			angle = end + (0.45f - end) * recovery;
			if (axe.GetAttackComboStep() == 3) { pitch = 0.25f * (1.0f - recovery); }
		}
	}
	const float yaw = worldTransform_.rotation_.y + angle;
	const float glow = axe.IsCharging() ? axe.GetChargeRatio() : axe.IsChargedAttack() && axe.IsAttacking() ? axe.GetAttackChargeRatio() : 0.0f;
	axeColor_.SetColor({1.0f, 1.0f - glow * 0.15f, 1.0f - glow * 0.55f, 1.0f});
	axeTransform_.scale_ = {kAxeModelScale, kAxeModelScale, kAxeModelScale};
	axeTransform_.rotation_ = {std::numbers::pi_v<float> * 0.5f + pitch, yaw, 0.0f};
	// OBJ原点ではなく柄の握りを回転中心にする。大きさは攻撃範囲や強化に依存させない。
	const auto local = MyMathUtility::MakeAffineMatrix(axeTransform_.scale_, axeTransform_.rotation_, {});
	const auto gripOffset = MyMathUtility::Transform({0.0f, kAxeModelGripY, 0.0f}, local);
	const Vector3 grip = {worldTransform_.translation_.x + std::sin(yaw) * 0.1f,
		worldTransform_.translation_.y + pivotY, worldTransform_.translation_.z + std::cos(yaw) * 0.1f};
	axeTransform_.translation_ = {grip.x - gripOffset.x, grip.y - gripOffset.y, grip.z - gripOffset.z};
	axeTransform_.matWorld_ = MyMathUtility::MakeAffineMatrix(axeTransform_.scale_, axeTransform_.rotation_, axeTransform_.translation_);
	axeTransform_.TransferMatrix();
}

void Player::UpdateBowVisual()
{
	const Bow& bow = weapons_.GetBow();
	const float draw = bow.IsWindingUp() ? 0.5f + 0.5f * bow.GetWindupRatio()
		: bow.IsCharging() ? 0.15f + bow.GetChargeRatio() * 0.85f : 0.0f;
	// OBJの高さ約3.36を約0.91単位へ縮小する。位置はプレイヤーから見た握りの相対座標。
	constexpr float kBowModelScale = 0.27f;
	bowTransform_.scale_ = {kBowModelScale, kBowModelScale, kBowModelScale};
	bowTransform_.translation_ = {0.28f, 0.25f, 0.48f - draw * 0.05f};
	bowTransform_.rotation_ = {0.0f, 0.0f, -draw * 0.08f};
	// 見た目用の親行列に追従するため、既存のひねり・引き・反動も弓に伝わる。
	bowTransform_.matWorld_ = MyMathUtility::Multiply(MyMathUtility::MakeAffineMatrix(
		bowTransform_.scale_, bowTransform_.rotation_, bowTransform_.translation_), visualTransform_.matWorld_);
	bowTransform_.TransferMatrix();
	bowColor_.SetColor({1.0f, 1.0f - draw * 0.15f, 1.0f - draw * 0.4f, 1.0f});
}

void Player::Draw()
{
	model_->Draw(visualTransform_, *camera_, &color_);
	if (weapons_.GetEquipped() == WeaponType::Axe && axeModel_)
	{
		axeModel_->Draw(axeTransform_, *camera_, &axeColor_); // OBJが指定したaxe.pngを使う。
	}
	else if (weapons_.GetEquipped() == WeaponType::Bow && bowModel_)
	{
		bowModel_->Draw(bowTransform_, *camera_, &bowColor_); // OBJが指定したbow.pngを使う。
	}
}
