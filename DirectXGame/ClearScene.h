#pragma once
#include "KamataEngine.h"
#include "Fade.h"

/// <summary>
/// クリアシーン
/// </summary>
class ClearScene
{
public:
	ClearScene();
	~ClearScene();

	// white1x1の色付き背景・クリアロゴ・フェードを生成する。
	void Initialize();
	// フェードと決定入力を更新し、戻る準備ができたら finished_ を立てる。
	void Update();
	// 2D背景とロゴの上に黒フェードを重ねる。
	void Draw();

	// フェードアウト完了の通知。シーン切り替え側でタイトルへ戻す際に使用する。
	bool IsFinished() const { return finished_; }

private:
	enum class Phase
	{
		kFadeIn,
		kMain,
		kFadeOut,
	};

	// フェードイン、入力待ち、フェードアウトの表示状態。
	Phase phase_ = Phase::kFadeIn;
	bool finished_ = false;

	// 各フェードにかける秒数。
	static inline const float kFadeDuration = 1.0f;

	// 背景色と、背景透過のクリア文字を別々に描画する。
	KamataEngine::Sprite* backgroundSprite_ = nullptr;
	KamataEngine::Sprite* clearLogoSprite_ = nullptr;
	// このシーンが所有するフェード。デストラクタで解放する。
	Fade* fade_ = nullptr;
};
