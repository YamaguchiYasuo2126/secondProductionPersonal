#include "GameScene.h"

#include "GameTime.h"
#include "MyMathUtility.h"
#include "SoundManager.h"
#include "GamePadInput.h"
#include "MeleeCollision.h"
#include "ThirdParty/nlohmann/json.hpp"
#include <2d/ImGuiManager.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>

using namespace KamataEngine;

GameScene::~GameScene()
{
	GameTime::SetTimeScale(1.0f); // スロー中にシーンが破棄されても、次のシーンへ速度を持ち越さない。
	arrows_.clear();
	hitEffects_.clear();
	bowShotEffects_.clear();
	axeShockwaves_.clear();
	axeSlashes_.clear();
	enemyManager_.Clear();
	player_.reset();
	delete playerModel_;
	delete bowModel_;
	delete axeModel_;
	delete arrowModel_;
	delete effectSphereModel_;
	delete effectBoxModel_;
	delete walkEnemyModel_;
	delete tileModel_;
	delete circleAssets_.model;
	delete circleAssets_.ringModel;
}

void GameScene::UpdateTransform(WorldTransform& transform)
{
	transform.matWorld_ = MyMathUtility::MakeAffineMatrix(
		transform.scale_, transform.rotation_, transform.translation_);
	transform.TransferMatrix();
}

void GameScene::Initialize()
{
	GameTime::SetTimeScale(1.0f);
	if (!insightScreenEffect_.Initialize()) { throw std::runtime_error("Failed to initialize the insight screen shader."); }
	// 配置データの読み込みを先に行い、モデルと描画用の姿勢を組み立てる。
	map_.Load("Resources/maps/rooms/topdown_room.tmj");
	playerModel_ = Model::CreateFromOBJ("player", true);
	// 制作済みOBJのテクスチャと輪郭を使い、演出用Sphereの所有は別にする。
	bowModel_ = Model::CreateFromOBJ("bow", false);
	axeModel_ = Model::CreateFromOBJ("axe", false);
	arrowModel_ = Model::CreateFromOBJ("arrow", false);
	effectSphereModel_ = Model::CreateFromOBJ("sphereEffectGrain", true);
	effectBoxModel_ = Model::CreateFromOBJ("boxEffectGrain", true);
	walkEnemyModel_ = Model::CreateFromOBJ("enemy", true);
	tileModel_ = Model::CreateFromOBJ("mountainStone", true);
	circleAssets_.model = Model::CreateFromOBJ("circle", false);
	circleAssets_.ringModel = Model::CreateFromOBJ("ring", false);
	circleAssets_.fillTexture = TextureManager::Load("circle/circle.png");
	circleAssets_.ringTexture = TextureManager::Load("ring/ring.png");
	whiteTextureHandle_ = TextureManager::Load("white1x1.png");
	weaponRingMenu_.Initialize(whiteTextureHandle_);
	upgradeMenu_.Initialize(whiteTextureHandle_);
	combatHudShape_.reset(Sprite::Create(whiteTextureHandle_, {}));
	const uint32_t phaseTexture = TextureManager::Load("UI/phase-hud.png");
	phaseBackground_.reset(Sprite::Create(whiteTextureHandle_, {380.0f, 10.0f}));
	phaseBackground_->SetSize({520.0f, 156.0f});
	phaseBackground_->SetColor({0.025f, 0.04f, 0.07f, 0.8f});
	phaseLabel_.reset(Sprite::Create(phaseTexture, {}, {1, 1, 1, 1}, {0.5f, 0.5f}));
	phaseLabel_->SetSize({640.0f, 40.0f});
	phaseDigit_.reset(Sprite::Create(phaseTexture, {}, {1, 0.8f, 0.3f, 1}, {0.5f, 0.5f}));
	phaseDigit_->SetSize({32.0f, 40.0f});
	// シーンが所有するスプライト。白テクスチャを色付けしてゲージに使う。
	chargeBackground_.reset(Sprite::Create(whiteTextureHandle_, {24.0f, 636.0f}));
	chargeFill_.reset(Sprite::Create(whiteTextureHandle_, {26.0f, 638.0f}));
	chargeBackground_->SetSize({244.0f, 20.0f});
	chargeBackground_->SetColor({0.05f, 0.08f, 0.12f, 0.85f});
	// 斧の通常コンボ段数と、硬直後の追加入力の受付時間を上段ゲージの上に表示する。
	for (size_t index = 0; index < axeComboMarks_.size(); ++index)
	{
		axeComboMarks_[index].reset(Sprite::Create(whiteTextureHandle_, {24.0f + 20.0f * static_cast<float>(index), 620.0f}));
		axeComboMarks_[index]->SetSize({12.0f, 12.0f});
	}
	axeComboWindowBackground_.reset(Sprite::Create(whiteTextureHandle_, {88.0f, 623.0f}));
	axeComboWindowFill_.reset(Sprite::Create(whiteTextureHandle_, {88.0f, 623.0f}));
	axeComboWindowBackground_->SetSize({176.0f, 6.0f});
	axeComboWindowBackground_->SetColor({0.05f, 0.08f, 0.12f, 0.85f});

	floorColors_[0].Initialize();
	floorColors_[0].SetColor({0.30f, 0.40f, 0.47f, 1.0f});
	floorColors_[1].Initialize();
	floorColors_[1].SetColor({0.38f, 0.48f, 0.53f, 1.0f});
	wallColor_.Initialize();
	wallColor_.SetColor({0.20f, 0.26f, 0.32f, 1.0f});

	// 全マス分の領域を確保する。実際の初期化・描画は床や壁があるマスだけ行う。
	const size_t cellCount = static_cast<size_t>(map_.Width()) * map_.Height();
	floorTransforms_ = std::make_unique<WorldTransform[]>(cellCount);
	wallTransforms_ = std::make_unique<WorldTransform[]>(cellCount);

	for (int32_t row = 0; row < map_.Height(); ++row)
	{
		for (int32_t column = 0; column < map_.Width(); ++column)
		{
			const int32_t index = row * map_.Width() + column;
			if (map_.HasFloor(column, row))
			{
				WorldTransform& tile = floorTransforms_[index];
				tile.Initialize();
				// タイル同士の隙間を隠すため、描画サイズは判定サイズより少し大きくする。
				tile.scale_ = {TopDownMap::kTileSize * 1.030f, 0.15f, TopDownMap::kTileSize * 1.030f};
				tile.translation_ = {map_.CellX(column), -0.20f, map_.CellZ(row)};
				UpdateTransform(tile);
			}

			if (map_.IsWall(column, row))
			{
				WorldTransform& wall = wallTransforms_[index];
				wall.Initialize();
				wall.scale_ = {TopDownMap::kTileSize * 1.02f, 3.0f, TopDownMap::kTileSize * 1.02f};
				wall.translation_ = {map_.CellX(column), 1.35f, map_.CellZ(row)};
				UpdateTransform(wall);
			}
		}
	}

	// Player にカメラを渡したあと、追従対象を登録して初期位置へ瞬間移動する。
	cameraController_.Initialize();
	player_ = std::make_unique<Player>();
	player_->Initialize(playerModel_, cameraController_.GetCamera(), &map_,
		{map_.SpawnX(), 0.40f, map_.SpawnZ()}, bowModel_, axeModel_);
	cameraController_.SetTarget(player_.get());
	cameraController_.Reset();
	LoadCombatSettings();
	enemyManager_.Initialize(walkEnemyModel_, cameraController_.GetCamera(), &map_, player_.get(), effectBoxModel_, whiteTextureHandle_, effectSphereModel_, circleAssets_);
	RestartPhases();
}

void GameScene::RestartPhases()
{
	insightScreenEffect_.Reset();
	axeSlashes_.clear();
	// 基礎調整値を保持し、HP・位置と今回の強化を初期状態へ戻す。
	arrows_.clear();
	axeShockwaves_.clear();
	hitEffects_.clear();
	bowShotEffects_.clear();
	enemyManager_.Clear();
	runProgress_.Reset();
	player_->ResetForRun({map_.SpawnX(), 0.4f, map_.SpawnZ()});
	player_->SetUpgradeModifiers(runProgress_.GetModifiers());
	player_->GetWeapons().CancelAttack();
	GameTime::SetTimeScale(1.0f);
	cameraController_.Reset();
	phaseController_.Reset();
	spawnBlocked_ = false;
}

void GameScene::UpdatePhases()
{
	const auto previousPhase = phaseController_.GetPhaseIndex();
	phaseController_.Update(GameTime::GetDeltaSeconds(), enemyManager_.GetAliveCount());
	if (phaseController_.GetPhaseIndex() != previousPhase)
	{
		// 前フェーズの矢・衝撃波が、出現したばかりの次の敵に命中するのを防ぐ。
		arrows_.clear();
		axeShockwaves_.clear();
		axeSlashes_.clear();
	}
	spawnBlocked_ = false;
	if (const auto request = phaseController_.GetSpawnRequest())
	{
		if (enemyManager_.TrySpawn(*request, enemySpawnHp_)) { phaseController_.NotifySpawned(); }
		else { spawnBlocked_ = true; } // 生成失敗を成功扱いせず、次フレームに再試行する。
	}
	if (phaseController_.IsRewardReady() && !runProgress_.IsChoosing())
	{
		runProgress_.OpenReward(phaseController_.IsBossPhase());
		upgradeMenu_.Open(phaseController_.IsBossPhase());
		weaponRingMenu_.Update(player_->GetWeapons(), false);
		player_->GetWeapons().CancelAttack();
		arrows_.clear();
		axeShockwaves_.clear();
		axeSlashes_.clear();
	}
}

void GameScene::Update()
{
	if (IsFinished()) { return; } // 完走後は入力を受けず、シーン切り替えを待つ。
	bool controlsEnabled = GetForegroundWindow() == WinApp::GetInstance()->GetHwnd();
#ifdef USE_IMGUI
	if (Input::GetInstance()->TriggerKey(DIK_F1)) { showCombatDebug_ = !showCombatDebug_; }
	DrawCombatDebug(); // 調整した値をこのフレームの発射から使えるよう、操作より先に描画登録する。
	controlsEnabled = controlsEnabled && !ImGui::GetIO().WantCaptureKeyboard;
#endif
	if (player_->IsDead())
	{
		insightScreenEffect_.Reset();
		GameTime::SetTimeScale(0.0f);
		weaponRingMenu_.Update(player_->GetWeapons(), false);
		if (controlsEnabled && (Input::GetInstance()->TriggerKey(DIK_R) || GamePadInput::IsConfirmTriggered())) { RestartPhases(); }
		return;
	}
	if (runProgress_.IsChoosing())
	{
		insightScreenEffect_.Reset();
		// 報酬は戦闘の合間の選択なので停止する。リングのスローとは独立して扱う。
		GameTime::SetTimeScale(0.0f);
		if (const auto choice = upgradeMenu_.Update(controlsEnabled))
		{
			if (runProgress_.Choose(*choice))
			{
				player_->SetUpgradeModifiers(runProgress_.GetModifiers());
				player_->GetWeapons().CancelAttack();
				player_->Heal(runProgress_.IsBossReward() ? 100.0f : 30.0f);
				phaseController_.CompleteReward();
			}
		}
		return; // 決定した同じフレームに攻撃・次のフェーズ開始を持ち込まない。
	}
	// 選択は時間倍率を掛けずに先に処理する。開閉した同じフレームから世界の速度を切り替える。
	const bool rewardPending = phaseController_.GetState() == PhaseController::State::Reward;
	const bool ringOwnsActions = weaponRingMenu_.Update(player_->GetWeapons(), controlsEnabled && !rewardPending);
	GameTime::SetTimeScale(player_->GetWeapons().IsSelecting() ? kWeaponRingTimeScale : 1.0f);
	// 敵の索敵が最新のプレイヤー位置を参照できるよう、プレイヤーを先に更新する。
	// リング操作中も移動は許可し、攻撃・回避の開始だけを止める。
	player_->Update(controlsEnabled, !ringOwnsActions && !rewardPending);
	if (player_->GetWeapons().GetAxe().JustStarted())
	{
		lastShotDamage_ = player_->GetWeapons().GetAxe().GetAttack().damage;
		SoundManager::GetInstance()->PlaySE(SoundEffect::kPlayerAttack,
			player_->GetWeapons().GetAxe().GetAttackComboStep() == 3 ? 0.65f : 0.45f);
	}
	// 既存演出を先に更新し、このフレームの新しい命中演出は初期姿勢で一度描く。
	for (HitEffect& effect : hitEffects_)
	{
		effect.Update();
	}
	hitEffects_.remove_if([](const HitEffect& effect) { return effect.IsDead(); });
	for (BowShotEffect& effect : bowShotEffects_) { effect.Update(GameTime::GetDeltaSeconds()); }
	bowShotEffects_.remove_if([](const BowShotEffect& effect) { return effect.IsDead(); });
	// リングは全体スロー、見切りは敵側だけ。重複時は小さい倍率を使う。
	const float enemySeconds = GameTime::GetUnscaledDeltaSeconds() * player_->GetInsight().EnemyScale(GameTime::GetTimeScale());
	enemyManager_.Update(enemySeconds);
	CheckAxeHits();
	UpdateAxeShockwaves();
	UpdateAxeSlashes();
	// Controllerが受理した発射通知から、シーンが矢を生成する。
	if (const auto shot = player_->GetWeapons().ConsumeBowShot())
	{
		lastShotDamage_ = shot->damage;
		const Vector3 facing = player_->GetFacingDirection();
		const Vector3& playerPosition = player_->GetWorldTransform().translation_;
		// 基本は全段1本。将来の武器強化で本数が増えても生成処理を共通で使える。
		for (int index = 0; index < shot->arrowCount; ++index)
		{
			const float angle = shot->arrowCount > 1
				? (static_cast<float>(index) / (shot->arrowCount - 1) - 0.5f) * shot->spreadRadians : 0.0f;
			const float cosine = std::cos(angle);
			const float sine = std::sin(angle);
			const Vector3 direction = {facing.x * cosine + facing.z * sine, 0.0f,
				facing.z * cosine - facing.x * sine};
			const Vector3 start = {playerPosition.x + direction.x * 0.7f,
				playerPosition.y + 0.2f, playerPosition.z + direction.z * 0.7f};
			arrows_.emplace_back(arrowModel_, cameraController_.GetCamera(), &map_, start, direction, *shot, effectSphereModel_);
		}
		const Vector3 muzzle = {playerPosition.x + facing.x * 0.55f, playerPosition.y + 0.3f,
			playerPosition.z + facing.z * 0.55f};
		bowShotEffects_.emplace_back(effectBoxModel_, cameraController_.GetCamera(), whiteTextureHandle_, muzzle, facing, *shot, circleAssets_);
		const SoundEffect sound = shot->finisher ? SoundEffect::kBowFinisher
			: shot->chargeRatio > 0.0f ? SoundEffect::kBowCharged
			: shot->comboStep == 2 ? SoundEffect::kBowTwist : SoundEffect::kBowQuick;
		SoundManager::GetInstance()->PlaySE(sound, shot->finisher ? 0.65f : 0.45f);
	}
	// 敵の所有権を渡さず、このフレームの命中候補だけを矢へ貸す。
	const auto enemyTargets = enemyManager_.GetTargets();
	for (Arrow& arrow : arrows_)
	{
		// 消える直前の命中位置で演出を出す。射程切れ・マップ外では通知されない。
		if (const auto hit = arrow.Update(GameTime::GetDeltaSeconds(), enemyTargets))
		{
			if (hit->type == Arrow::HitType::Enemy)
			{
				if (hit->enemy->TakeHit(hit->damage, hit->direction, hit->finisher ? 4.0f : 0.0f))
				{
					lastAppliedDamage_ = hit->enemy->GetLastDamage();
					hitEffects_.emplace_back(effectSphereModel_, effectBoxModel_, cameraController_.GetCamera(),
						whiteTextureHandle_, HitEffect::Type::Enemy, hit->position, hit->direction, hit->impactScale);
					if (hit->finisher) { cameraController_.StartShake(0.06f, 0.12f); }
					if (hit->enemy->GetHp() <= 0.0f)
					{
						SoundManager::GetInstance()->PlaySE(SoundEffect::kEnemyDeath);
					}
				}
			}
			else
			{
				hitEffects_.emplace_back(effectSphereModel_, effectBoxModel_, cameraController_.GetCamera(),
					whiteTextureHandle_, HitEffect::Type::Wall, hit->position, hit->direction, hit->impactScale);
			}
		}
	}
	// 命中・射程・地形によって消滅した矢の描画データを解放する。
	arrows_.remove_if([](const Arrow& arrow) { return !arrow.IsAlive(); });
	if (enemyManager_.ResolvePlayerAttacks(*player_, enemySeconds)) { cameraController_.StartShake(0.12f, 0.16f); }
	if (!player_->IsDead()) { UpdatePhases(); } // 敗北と全滅が重なった場合は敗北を優先する。

	// 全移動が確定したあとでカメラを追従させる。
	cameraController_.Update();
	UpdateInsightScreenEffect();
}

void GameScene::UpdateInsightScreenEffect()
{
	if (player_->IsDead() || runProgress_.IsChoosing() || IsFinished()) { insightScreenEffect_.Reset(); return; }
	const auto* camera = cameraController_.GetCamera();
	const auto viewProjection = MyMathUtility::Multiply(camera->matView, camera->matProjection);
	const auto ndc = MyMathUtility::Transform(player_->GetWorldTransform().translation_, viewProjection);
	const Vector2 center{(ndc.x + 1.0f) * 0.5f, (1.0f - ndc.y) * 0.5f};
	insightScreenEffect_.Update(player_->GetInsight().IsActive(), GameTime::GetUnscaledDeltaSeconds(), center);
}

void GameScene::CheckAxeHits()
{
	const Axe& axe = player_->GetWeapons().GetAxe();
	if (player_->GetWeapons().GetEquipped() != WeaponType::Axe || !axe.IsHitWindow()) { return; }
	const Vector3& origin = player_->GetWorldTransform().translation_;
	const auto facing = player_->GetWeapons().GetAxeDirection();
	const Vector3 direction = {facing.x, 0.0f, facing.z};
	constexpr float kDegreesToRadians = 3.14159265f / 180.0f;
	for (const auto& enemy : enemyManager_.GetEnemies())
	{
		if (!enemy->IsHittable()) { continue; }
		const Vector3& position = enemy->GetWorldTransform().translation_;
		if (!MeleeCollision::SectorHitsCircle(position.x - origin.x, position.z - origin.z,
			direction.x, direction.z, axe.GetAttack().range,
			Axe::kHalfAngleDegrees * kDegreesToRadians, enemy->GetHitRadius())) { continue; }
		// 範囲内でも敵中心までの間に壁・床なしがあれば命中させない。
		if (map_.SegmentHitsSolid(origin.x, origin.z, position.x, position.z)) { continue; }
		// 判定が数フレーム続いても、同じ一振りでは各敵のHPを一度だけ減らす。
		if (!player_->GetWeapons().RegisterAxeHit(enemy->GetId())) { continue; }
		const Vector3 impact = {position.x - direction.x * 0.35f, origin.y + 0.3f,
			position.z - direction.z * 0.35f};
		ApplyAxeDamage(*enemy, axe.GetAttack().damage, direction, impact, axe.GetAttackComboStep() == 3 ? 1.8f : 1.3f);
	}
}

void GameScene::ApplyAxeDamage(BaseEnemy& enemy, float damage, const Vector3& direction, const Vector3& position, float intensity)
{
	if (!enemy.TakeHit(damage, direction, 2.5f)) { return; }
	lastAppliedDamage_ = enemy.GetLastDamage();
	hitEffects_.emplace_back(effectSphereModel_, effectBoxModel_, cameraController_.GetCamera(),
		whiteTextureHandle_, HitEffect::Type::Enemy, position, direction, intensity);
	cameraController_.StartShake(intensity >= 1.7f ? 0.055f : 0.035f, 0.08f);
	if (enemy.GetHp() <= 0.0f) { SoundManager::GetInstance()->PlaySE(SoundEffect::kEnemyDeath); }
}

void GameScene::UpdateAxeShockwaves()
{
	for (auto& wave : axeShockwaves_) { wave.Update(GameTime::GetDeltaSeconds()); }
	if (const auto impact = player_->GetWeapons().ConsumeAxeShockwave())
	{
		const Vector3& playerPosition = player_->GetWorldTransform().translation_;
		const auto facing = player_->GetWeapons().GetAxeDirection();
		// 刃の先端が着地する地点。壁に密着していても壁の向こうへ発生させない。
		const float distance = player_->GetWeapons().GetAxe().GetAttack().range * 0.74f;
		float ratio = 1.0f;
		if (const auto wall = map_.FirstSolidHitFraction(playerPosition.x, playerPosition.z,
			playerPosition.x + facing.x * distance, playerPosition.z + facing.z * distance))
		{
			ratio = (std::max)(0.0f, *wall - 0.05f / distance);
		}
		const Vector3 center = {playerPosition.x + facing.x * distance * ratio, 0.0f, playerPosition.z + facing.z * distance * ratio};
		axeShockwaves_.emplace_back(effectSphereModel_, effectBoxModel_, cameraController_.GetCamera(), whiteTextureHandle_, &map_, center, *impact, circleAssets_);
		cameraController_.StartShake(0.05f + impact->chargeRatio * 0.06f, 0.12f + impact->chargeRatio * 0.08f);
		SoundManager::GetInstance()->PlaySE(SoundEffect::kPlayerAttack, 0.6f);
	}
	for (auto& wave : axeShockwaves_)
	{
		for (const auto& enemy : enemyManager_.GetEnemies())
		{
			if (!enemy->IsHittable()) { continue; }
			const Vector3& position = enemy->GetWorldTransform().translation_;
			const float dx = position.x - wave.Center().x, dz = position.z - wave.Center().z;
			if (!wave.State().Reaches(dx, dz, enemy->GetHitRadius())) { continue; }
			if (map_.SegmentHitsSolid(wave.Center().x, wave.Center().z, position.x, position.z)) { continue; }
			if (!wave.State().RegisterHit(enemy->GetId())) { continue; }
			const float length = std::sqrt(dx * dx + dz * dz);
			const Vector3 direction = length > 0.0001f ? Vector3{dx / length, 0.0f, dz / length} : Vector3{0.0f, 0.0f, 1.0f};
			ApplyAxeDamage(*enemy, wave.State().Impact().damage, direction, {position.x, 0.7f, position.z}, 1.3f + wave.State().Impact().chargeRatio);
		}
	}
	axeShockwaves_.remove_if([](const AxeShockwave& wave) { return wave.IsDead(); });
}

void GameScene::UpdateAxeSlashes()
{
	if (const auto attack = player_->GetWeapons().ConsumeAxeSlash())
	{
		const auto& position = player_->GetWorldTransform().translation_;
		const auto facing = player_->GetWeapons().GetAxeDirection();
		const float distance = player_->GetWeapons().GetAxe().GetAttack().range * 0.74f;
		float fraction = 1;
		if (const auto wall = map_.FirstSolidHitFraction(position.x, position.z, position.x + facing.x * distance, position.z + facing.z * distance))
		{
			fraction = (std::max)(0.0f, *wall - 0.05f / distance);
		}
		const Vector3 origin{position.x + facing.x * distance * fraction, 0.08f, position.z + facing.z * distance * fraction};
		for (int index = 0; index < attack->count; ++index)
		{
			const float angle = static_cast<float>(index) * 1.570796327f;
			const Vector3 direction{facing.x * std::cos(angle) + facing.z * std::sin(angle), 0,
				facing.z * std::cos(angle) - facing.x * std::sin(angle)};
			axeSlashes_.emplace_back(circleAssets_, cameraController_.GetCamera(), &map_, origin, direction, *attack);
		}
	}
	const auto targets = enemyManager_.GetTargets();
	for (auto& slash : axeSlashes_)
	{
		for (const auto& hit : slash.Update(GameTime::GetDeltaSeconds(), targets))
		{
			ApplyAxeDamage(*hit.enemy, hit.damage, hit.direction, hit.position, 1.2f);
		}
	}
	axeSlashes_.remove_if([](const AxeSlash& slash) { return !slash.IsAlive(); });
}

void GameScene::Draw()
{
	Model::PreDraw();
	for (int32_t row = 0; row < map_.Height(); ++row)
	{
		for (int32_t column = 0; column < map_.Width(); ++column)
		{
			if (map_.HasFloor(column, row))
			{
				const int32_t index = row * map_.Width() + column;
				tileModel_->Draw(floorTransforms_[index], *cameraController_.GetCamera(), whiteTextureHandle_, &floorColors_[(column + row) % 2]);
			}
		}
	}
	for (int32_t row = 0; row < map_.Height(); ++row)
	{
		for (int32_t column = 0; column < map_.Width(); ++column)
		{
			if (map_.IsWall(column, row))
			{
				const int32_t index = row * map_.Width() + column;
				tileModel_->Draw(wallTransforms_[index], *cameraController_.GetCamera(), whiteTextureHandle_, &wallColor_);
			}
		}
	}
	for (const Arrow& arrow : arrows_)
	{
		arrow.Draw();
	}
	enemyManager_.Draw();
	player_->Draw();
	Model::PostDraw();
	// 不透明モデルのあとに通常のアルファ合成で粒を描く。地形の奥の粒は深度判定で隠す。
	Model::PreDraw();
	for (HitEffect& effect : hitEffects_)
	{
		effect.Draw();
	}
	for (const BowShotEffect& effect : bowShotEffects_) { effect.Draw(); }
	for (auto& wave : axeShockwaves_) { wave.Draw(); }
	for (auto& slash : axeSlashes_) { slash.Draw(); }
	Model::PostDraw();
	insightScreenEffect_.Draw(); // 世界へだけ重ね、HUD・リング・報酬カードはこのあとに描く。
	DrawBowHud();
	DrawPhaseHud();
	weaponRingMenu_.Draw(player_->GetWeapons());
	upgradeMenu_.Draw(runProgress_);
}

void GameScene::DrawBowHud()
{
	const Bow& bow = player_->GetWeapons().GetBow();
	const float charge = bow.GetChargeRatio();
	// 溜めていない間は、コンボ受付中の段数を橙色で1/3ずつ表示する。
	const Axe& axe = player_->GetWeapons().GetAxe();
	const bool usingAxe = player_->GetWeapons().GetEquipped() == WeaponType::Axe;
	// 斧装備時は上段を再攻撃までの進行度にする。満タンなら次の一振りが可能。
	const float upperRatio = usingAxe ? (axe.IsCharging() ? axe.GetChargeRatio() : axe.IsAttacking() ? std::clamp(axe.GetElapsed() /
		axe.GetDuration(), 0.0f, 1.0f) : 1.0f)
		: bow.IsCharging() ? charge : static_cast<float>(bow.GetComboStep()) / 3.0f;
	chargeFill_->SetSize({240.0f * upperRatio, 16.0f});
	chargeFill_->SetColor(usingAxe ? (axe.IsCharging() ? Vector4{1.0f, 0.65f, 0.15f, 1.0f} : Vector4{0.55f, 0.85f, 1.0f, 1.0f})
		: !bow.IsCharging() ? Vector4{1.0f, 0.45f, 0.15f, 1.0f}
		: charge >= 1.0f ? Vector4{1.0f, 0.85f, 0.2f, 1.0f} : Vector4{0.25f, 0.75f, 1.0f, 1.0f});
	Sprite::PreDraw();
	chargeBackground_->Draw();
	if (upperRatio > 0.0f) { chargeFill_->Draw(); }
	if (usingAxe)
	{
		const int step = axe.GetComboStep();
		const Vector4 comboColor = step == 3 ? Vector4{1.0f, 0.75f, 0.2f, 1.0f} : Vector4{0.35f, 0.85f, 1.0f, 1.0f};
		for (size_t index = 0; index < axeComboMarks_.size(); ++index)
		{
			axeComboMarks_[index]->SetColor(static_cast<int>(index) < step ? comboColor : Vector4{0.16f, 0.2f, 0.26f, 1.0f});
			axeComboMarks_[index]->Draw();
		}
		axeComboWindowBackground_->Draw();
		if (axe.GetComboRemaining() > 0.0f)
		{
			axeComboWindowFill_->SetSize({176.0f * axe.GetComboRemaining() / Axe::kComboWindow, 6.0f});
			axeComboWindowFill_->SetColor(comboColor);
			axeComboWindowFill_->Draw();
		}
	}
	Sprite::PostDraw();
}

void GameScene::DrawPhaseHud()
{
	// 同じアトラスのラベルと数字を使い回す。ImGui無効時も進行・完走が分かる。
	const auto label = [this](int row, float x, float y)
	{
		phaseLabel_->SetTextureRect({0.0f, static_cast<float>(row) * 40.0f}, {640.0f, 40.0f});
		phaseLabel_->SetPosition({x, y});
		phaseLabel_->Draw();
	};
	const auto number = [this](std::size_t value, float x, float y)
	{
		const std::string digits = std::to_string(value);
		for (std::size_t index = 0; index < digits.size(); ++index)
		{
			phaseDigit_->SetTextureRect({static_cast<float>(digits[index] - '0') * 32.0f, 400.0f}, {32.0f, 40.0f});
			phaseDigit_->SetPosition({x + (static_cast<float>(index) - static_cast<float>(digits.size() - 1) * 0.5f) * 22.0f, y});
			phaseDigit_->Draw();
		}
	};
	Sprite::PreDraw();
	phaseBackground_->Draw();
	label(0, 560.0f, 34.0f);
	number(phaseController_.GetPhaseIndex() + 1, 652.0f, 34.0f);
	label(1, 680.0f, 34.0f);
	number(phaseController_.GetPhaseCount(), 708.0f, 34.0f);
	label(2, 526.0f, 66.0f);
	number(enemyManager_.GetAliveCount(), 582.0f, 66.0f);
	label(3, 692.0f, 66.0f);
	number(phaseController_.GetRemainingSpawnCount(), 764.0f, 66.0f);
	int stateRow = 4;
	switch (phaseController_.GetState())
	{
	case PhaseController::State::Preparing: stateRow = 4; break;
	case PhaseController::State::Battle: stateRow = spawnBlocked_ ? 9 : phaseController_.IsBossPhase() ? 20 : 5; break;
	case PhaseController::State::Reward: stateRow = 11; break;
	case PhaseController::State::Intermission: stateRow = 6; break;
	case PhaseController::State::Complete: stateRow = 7; break;
	}
	label(player_->IsDead() ? 14 : stateRow, 640.0f, 102.0f);
	if (player_->IsDead()) { label(15, 640.0f, 138.0f); }
	const auto rectangle = [this](float x, float y, float width, float height, const Vector4& color)
	{
		combatHudShape_->SetPosition({x, y});
		combatHudShape_->SetSize({width, height});
		combatHudShape_->SetColor(color);
		combatHudShape_->Draw();
	};
	label(12, 46, 520);
	number(static_cast<std::size_t>(std::ceil(player_->GetHp())), 110, 520);
	rectangle(24, 543, 244, 14, {0.04f, 0.05f, 0.06f, 0.9f});
	if (!player_->IsDead()) { rectangle(26, 545, 240 * player_->GetHp() / player_->GetMaxHp(), 10, {0.2f, 0.9f, 0.4f, 1}); }
	const auto& modifiers = runProgress_.GetModifiers();
	label(17, 100, 574);
	number(static_cast<std::size_t>(std::lround(modifiers.comboRecovery * 100)), 212, 574);
	label(18, 92, 598);
	number(static_cast<std::size_t>(1 + modifiers.extraArrows), 212, 598);
	label(19, 350, 574);
	number(static_cast<std::size_t>(std::lround(modifiers.chargeTime * 100)), 464, 574);
	if (modifiers.ricochet) { label(21, 1040, 545); }
	if (modifiers.axeSlash) { label(22, 1040, 575); }
	if (modifiers.insight) { label(player_->GetInsight().IsActive() ? 25 : player_->GetInsight().Cooldown() > 0 ? 24 : 23, 1040, 605); }
	if (const auto* boss = enemyManager_.GetBoss())
	{
		label(13, 640, 184);
		rectangle(438, 206, 404, 16, {0.05f, 0.02f, 0.02f, 0.95f});
		rectangle(440, 208, 400 * boss->GetHp() / boss->GetMaxHp(), 12, {0.9f, 0.15f, 0.08f, 1});
		number(static_cast<std::size_t>(std::ceil(boss->GetHp())), 640, 244);
	}
	Sprite::PostDraw();
}

void GameScene::LoadCombatSettings()
{
	try
	{
		std::ifstream file("Resources/combat-settings.json");
		if (!file) { throw std::runtime_error("Cannot open Resources/combat-settings.json"); }
		nlohmann::json json;
		file >> json;
		const auto& values = json.at("bow");
		Bow::AttackPower power;
		power.first = values.value("first", power.first);
		power.second = values.value("second", power.second);
		power.finisher = values.value("finisher", power.finisher);
		power.chargeMin = values.value("chargeMin", power.chargeMin);
		power.chargeMax = values.value("chargeMax", power.chargeMax);
		Axe::Settings axeSettings;
		// 斧の項目がない既存ファイルも、そのまま既定値で読み込める。
		if (json.contains("axe"))
		{
			axeSettings.damage = json.at("axe").value("damage", axeSettings.damage);
			axeSettings.range = json.at("axe").value("range", axeSettings.range);
			axeSettings.chargeMinDamage = json.at("axe").value("chargeMinDamage", axeSettings.chargeMinDamage);
			axeSettings.chargeMaxDamage = json.at("axe").value("chargeMaxDamage", axeSettings.chargeMaxDamage);
			axeSettings.chargeMinRadius = json.at("axe").value("chargeMinRadius", axeSettings.chargeMinRadius);
			axeSettings.chargeMaxRadius = json.at("axe").value("chargeMaxRadius", axeSettings.chargeMaxRadius);
			axeSettings.secondDamage = json.at("axe").value("secondDamage", axeSettings.secondDamage);
			axeSettings.finisherDamage = json.at("axe").value("finisherDamage", axeSettings.finisherDamage);
		}
		Health validation;
		validation.Reset(json.value("enemyMaxHp", 50.0f));
		// すべて読み込めたあとで適用し、途中エラーなら現在の設定を保持する。
		player_->GetWeapons().SetBowAttackPower(power);
		player_->GetWeapons().SetAxeSettings(axeSettings);
		enemySpawnHp_ = validation.Maximum();
		combatSettingsMessage_ = "Loaded. Enemy HP applies to future spawns.";
	}
	catch (const std::exception& error) { combatSettingsMessage_ = error.what(); }
}

void GameScene::SaveCombatSettings()
{
	try
	{
		const Bow::AttackPower& power = player_->GetWeapons().GetBow().GetAttackPower();
		const Axe::Settings& axeSettings = player_->GetWeapons().GetAxe().GetSettings();
		const nlohmann::json json = {
			{"bow", {{"first", power.first}, {"second", power.second}, {"finisher", power.finisher},
				{"chargeMin", power.chargeMin}, {"chargeMax", power.chargeMax}}},
			{"axe", {{"damage", axeSettings.damage}, {"range", axeSettings.range},
				{"chargeMinDamage", axeSettings.chargeMinDamage}, {"chargeMaxDamage", axeSettings.chargeMaxDamage},
				{"chargeMinRadius", axeSettings.chargeMinRadius}, {"chargeMaxRadius", axeSettings.chargeMaxRadius},
				{"secondDamage", axeSettings.secondDamage}, {"finisherDamage", axeSettings.finisherDamage}}},
			{"enemyMaxHp", enemySpawnHp_}};
		std::ofstream file("Resources/combat-settings.json");
		if (!file) { throw std::runtime_error("Cannot write Resources/combat-settings.json"); }
		file << json.dump(2) << '\n';
		file.flush();
		if (!file) { throw std::runtime_error("Failed to save combat settings"); }
		combatSettingsMessage_ = "Saved Resources/combat-settings.json";
	}
	catch (const std::exception& error) { combatSettingsMessage_ = error.what(); }
}

void GameScene::DrawCombatDebug()
{
#ifdef USE_IMGUI
	if (!showCombatDebug_) { return; }
	ImGui::SetNextWindowSize(ImVec2(400.0f, 560.0f), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Combat tuning (F1)"))
	{
		ImGui::Text("Weapon: %s", player_->GetWeapons().GetEquipped() == WeaponType::Bow ? "Bow" : "Axe");
		ImGui::TextWrapped("Hold Tab: weapon ring / 1,2 or mouse: select / Release Tab: equip");
		ImGui::TextWrapped("SPACE: attack / Shift: dodge / Right click: cancel ring");
		ImGui::TextWrapped("Pad: left stick move / hold-release X: attack or charge / RB: dodge");
		ImGui::TextWrapped("Hold LB: ring / right stick: select / release LB: equip / B: cancel");
		ImGui::Text("Ring game speed: %.0f%% (movement allowed)", kWeaponRingTimeScale * 100.0f);
		ImGui::Text("Rewards %zu | HP %.0f / %.0f", runProgress_.GetRewardCount(), player_->GetHp(), player_->GetMaxHp());
		const auto& upgrades = runProgress_.GetModifiers();
		ImGui::Text("Upgrade: power x%.2f | arrows %d | axe area x%.2f", upgrades.damage, 1 + upgrades.extraArrows, upgrades.axeArea);
		ImGui::TextWrapped("Values below are base values. Run upgrades apply when attacks start. Boss HP: base enemy HP x8.");
		Bow::AttackPower power = player_->GetWeapons().GetBow().GetAttackPower();
		bool changed = ImGui::DragFloat("Quick shot", &power.first, 0.5f, 0.0f, 10000.0f, "%.1f");
		changed |= ImGui::DragFloat("Twist shot", &power.second, 0.5f, 0.0f, 10000.0f, "%.1f");
		changed |= ImGui::DragFloat("Finisher", &power.finisher, 0.5f, 0.0f, 10000.0f, "%.1f");
		changed |= ImGui::DragFloat("Charge minimum", &power.chargeMin, 0.5f, 0.0f, 10000.0f, "%.1f");
		changed |= ImGui::DragFloat("Charge maximum", &power.chargeMax, 0.5f, 0.0f, 10000.0f, "%.1f");
		if (changed) { player_->GetWeapons().SetBowAttackPower(power); }
		ImGui::TextWrapped("Power is fixed when each arrow is fired. Charge damage interpolates from minimum to maximum.");
		ImGui::Separator();
		Axe::Settings axeSettings = player_->GetWeapons().GetAxe().GetSettings();
		bool axeChanged = ImGui::DragFloat("Axe hit 1 power", &axeSettings.damage, 0.5f, 0.0f, 10000.0f, "%.1f");
		axeChanged |= ImGui::DragFloat("Axe hit 2 power", &axeSettings.secondDamage, 0.5f, 0.0f, 10000.0f, "%.1f");
		axeChanged |= ImGui::DragFloat("Axe hit 3 power", &axeSettings.finisherDamage, 0.5f, 0.0f, 10000.0f, "%.1f");
		axeChanged |= ImGui::DragFloat("Axe range", &axeSettings.range, 0.05f, 0.5f, 10.0f, "%.2f");
		axeChanged |= ImGui::DragFloat("Axe charge min power", &axeSettings.chargeMinDamage, 1.0f, 0.0f, 10000.0f, "%.1f");
		axeChanged |= ImGui::DragFloat("Axe charge max power", &axeSettings.chargeMaxDamage, 1.0f, 0.0f, 10000.0f, "%.1f");
		axeChanged |= ImGui::DragFloat("Shockwave min radius", &axeSettings.chargeMinRadius, 0.1f, 0.5f, 12.0f, "%.2f");
		axeChanged |= ImGui::DragFloat("Shockwave max radius", &axeSettings.chargeMaxRadius, 0.1f, 0.5f, 12.0f, "%.2f");
		if (axeChanged) { player_->GetWeapons().SetAxeSettings(axeSettings); }
		ImGui::TextWrapped("Axe: release to swing. Hold to charge a downward slam. Power/radius are fixed on release.");
		ImGui::Text("Axe combo: %d / 3   Next input: %.2fs", player_->GetWeapons().GetAxe().GetComboStep(), player_->GetWeapons().GetAxe().GetComboRemaining());
		ImGui::Separator();
		ImGui::DragFloat("New enemy HP", &enemySpawnHp_, 1.0f, 1.0f, 10000.0f, "%.1f");
		Health hpValidation;
		hpValidation.Reset(enemySpawnHp_);
		enemySpawnHp_ = hpValidation.Maximum();
		ImGui::Text("Phase %zu / %zu   Alive: %zu   Not spawned: %zu",
			phaseController_.GetPhaseIndex() + 1, phaseController_.GetPhaseCount(),
			enemyManager_.GetAliveCount(), phaseController_.GetRemainingSpawnCount());
		if (spawnBlocked_) { ImGui::TextWrapped("No safe spawn position. Move to an open area."); }
		if (ImGui::Button("Restart 4 phases")) { RestartPhases(); }
		ImGui::SameLine();
		if (ImGui::Button("Defeat active enemies")) { enemyManager_.DefeatAll(); }
		if (ImGui::Button("Defaults"))
		{
			player_->GetWeapons().SetBowAttackPower(Bow::AttackPower{});
			player_->GetWeapons().SetAxeSettings(Axe::Settings{});
			enemySpawnHp_ = 50.0f;
		}
		if (ImGui::Button("Save")) { SaveCombatSettings(); }
		ImGui::SameLine();
		if (ImGui::Button("Reload")) { LoadCombatSettings(); }
		ImGui::TextWrapped("%s", combatSettingsMessage_.c_str());
		ImGui::Text("Last attack power: %.1f", lastShotDamage_);
		ImGui::Text("Last applied HP damage: %.1f", lastAppliedDamage_);
		ImGui::Separator();
		int index = 0;
		for (const auto& enemy : enemyManager_.GetEnemies())
		{
			ImGui::PushID(index);
			ImGui::Text("Enemy %d  HP %.1f / %.1f  Last hit %.1f", index + 1,
				enemy->GetHp(), enemy->GetMaxHp(), enemy->GetLastDamage());
			ImGui::ProgressBar(enemy->GetHp() / enemy->GetMaxHp(), ImVec2(-1.0f, 0.0f));
			ImGui::PopID();
			++index;
		}
	}
	ImGui::End();
#endif
}
