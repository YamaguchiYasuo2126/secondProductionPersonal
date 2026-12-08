#pragma once

#include "KamataEngine.h"
#include "Arrow.h"
#include "BaseEnemy.h"
#include "CameraController.h"
#include "HitEffect.h"
#include "BowShotEffect.h"
#include "Player.h"
#include "TopDownMap.h"
#include "WeaponRingMenu.h"
#include "AxeShockwave.h"
#include "AxeSlash.h"
#include "EnemyManager.h"
#include "PhaseController.h"
#include "RunProgress.h"
#include "UpgradeMenu.h"
#include "RushAimScreenEffect.h"

#include <cstdint>
#include <array>
#include <list>
#include <memory>
#include <vector>
#include <string>

// 見下ろしゲームのマップ、プレイヤー、固定角度カメラを組み立てる。
class GameScene {
public:
	GameScene() = default;
	// 参照先を使う矢・敵・プレイヤーを先に破棄してから、共有モデルを解放する。
	~GameScene();

	// Tiledマップと描画・カメラ・プレイヤーを初期化し、第1フェーズの準備を開始する。
	void Initialize();
	// 各オブジェクトの更新、矢の命中通知、消滅済み要素の削除をまとめる。
	void Update();
	// 床・壁・矢・敵・プレイヤーを共通の3D描画区間で描く。
	void Draw();
	// 最終フェーズの報酬確定後、mainがClearSceneへ切り替えるための通知。
	bool IsFinished() const { return phaseController_.GetState() == PhaseController::State::Complete; }

private:
	// リング表示中の世界の速度。入力・UIはこの倍率を掛けずに処理する。
	static constexpr float kWeaponRingTimeScale = 0.2f;
	// 配置と地形判定を所有するマップ。座標は XZ 平面。
	TopDownMap map_;
	// 固定角度と追従位置を管理し、全オブジェクトに同じカメラを渡す。
	CameraController cameraController_;
	// プレイヤーの寿命をシーンが管理する。
	std::unique_ptr<Player> player_;
	WeaponRingMenu weaponRingMenu_; // メニュー表示と入力を担当し、武器状態はPlayer内Controllerを参照する。
	// 飛行中の矢を所有する。WorldTransform を移動・複写せずに追加できる list を使う。
	std::list<Arrow> arrows_;
	// 命中演出を所有する。矢・敵が消えたあとも演出の寿命まで残す。
	std::list<HitEffect> hitEffects_;
	std::list<BowShotEffect> bowShotEffects_;
	std::list<AxeShockwave> axeShockwaves_; // 着地した衝撃波は、武器を切り替えても寿命まで残る。
	std::list<AxeSlash> axeSlashes_;
	EnemyManager enemyManager_; // 敵の寿命・配置候補・生存数を管理する。
	PhaseController phaseController_; // 出現予定と全滅による次フェーズへの進行を管理する。
	RunProgress runProgress_; // 今回のプレイで獲得した強化。
	UpgradeMenu upgradeMenu_;
	RushAimScreenEffect insightScreenEffect_; // 見切りの成功・持続を3D画面へ重ねる。
	bool spawnBlocked_ = false; // 安全な出現位置がないときのHUD通知。
	// モデルはシーンが生成・解放する。同種のオブジェクトはモデルを共有する。
	KamataEngine::Model* playerModel_ = nullptr;
	KamataEngine::Model* bowModel_ = nullptr;
	KamataEngine::Model* axeModel_ = nullptr;
	KamataEngine::Model* arrowModel_ = nullptr;
	KamataEngine::Model* effectSphereModel_ = nullptr; // 矢・弓のモデルと分け、命中・衝撃波・軌跡に使う。
	KamataEngine::Model* effectBoxModel_ = nullptr;
	KamataEngine::Model* walkEnemyModel_ = nullptr;
	KamataEngine::Model* tileModel_ = nullptr;
	CircleAssets circleAssets_; // circle/ringモデルはSceneが所有し、各演出へ貸す。
	// row * マップ幅 + column の添字で、各マスの床・壁の描画姿勢を保持する。
	std::unique_ptr<KamataEngine::WorldTransform[]> floorTransforms_;
	std::unique_ptr<KamataEngine::WorldTransform[]> wallTransforms_;
	// 床の市松模様用の2色と、壁の共通色。
	KamataEngine::ObjectColor floorColors_[2];
	KamataEngine::ObjectColor wallColor_;
	// 材質の画像に左右されず、指定色を表示するための白テクスチャ。
	uint32_t whiteTextureHandle_ = 0;
	// チャージ量（溜めていない間はコンボ段数）を表示するHUD。
	std::unique_ptr<KamataEngine::Sprite> chargeBackground_;
	std::unique_ptr<KamataEngine::Sprite> chargeFill_;
	std::array<std::unique_ptr<KamataEngine::Sprite>, 3> axeComboMarks_;
	std::unique_ptr<KamataEngine::Sprite> axeComboWindowBackground_;
	std::unique_ptr<KamataEngine::Sprite> axeComboWindowFill_;
	// ImGuiを使わない構成でも、フェーズと残り敵数を確認できるHUD。
	std::unique_ptr<KamataEngine::Sprite> phaseBackground_;
	std::unique_ptr<KamataEngine::Sprite> phaseLabel_;
	std::unique_ptr<KamataEngine::Sprite> phaseDigit_;
	std::unique_ptr<KamataEngine::Sprite> combatHudShape_; // プレイヤーとボスのHPバーを描く。
	float enemySpawnHp_ = 50.0f; // 調整後に新しく出現する敵へ適用する。
	float lastShotDamage_ = 0.0f;
	float lastAppliedDamage_ = 0.0f;
	bool showCombatDebug_ = true;
	std::string combatSettingsMessage_;

	// 固定配置した床・壁の姿勢を GPU へ転送する共通処理。
	static void UpdateTransform(KamataEngine::WorldTransform& transform);
	void DrawBowHud();
	void RestartPhases(); // 敗北・デバッグ再開始時は強化を消し、第1フェーズへ戻す。
	void UpdatePhases(); // ダメージが確定したあとで全滅と出現依頼を接続する。
	void DrawPhaseHud();
	void CheckAxeHits(); // 敵の位置と地形を使った近接命中判定。攻撃の時間管理は Axe が担当する。
	void UpdateAxeShockwaves();
	void UpdateAxeSlashes();
	void UpdateInsightScreenEffect();
	void ApplyAxeDamage(BaseEnemy& enemy, float damage, const KamataEngine::Vector3& direction,
		const KamataEngine::Vector3& position, float intensity);
	void DrawCombatDebug();
	void LoadCombatSettings();
	void SaveCombatSettings();
};
