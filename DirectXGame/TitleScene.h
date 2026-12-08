#pragma once

#include "Fade.h"
#include "KamataEngine.h"

#include <memory>

// 色付きの仮背景とロゴだけを表示し、開始入力とフェードを管理するタイトル画面。
class TitleScene {
public:
	// このシーンが生成した背景とロゴを解放する。
	~TitleScene();
	// white1x1の色付き背景・ロゴ・フェードを生成する。
	void Initialize();
	// フェードの進行と決定入力を更新する。
	void Update();
	// 2D背景・ロゴ・フェードの順に描く。
	void Draw();
	// main が GameScene へ切り替えるための、フェードアウト完了通知。
	bool IsFinished() const { return finished_; }

private:
	// フェードイン完了後だけ開始入力を受け付け、フェードアウト終了で遷移する。
	enum class Phase { kFadeIn, kMain, kFadeOut };
	// フェードの所要秒数。
	static constexpr float kFadeDuration = 2.0f;

	// 現在の表示段階と、遷移可能になったことを表すフラグ。
	Phase phase_ = Phase::kFadeIn;
	bool finished_ = false;
	// シーン所有の全画面の単色背景と、中央のタイトルロゴ。
	KamataEngine::Sprite* backgroundSprite_ = nullptr;
	KamataEngine::Sprite* titleLogoSprite_ = nullptr;
	// 画面全体を覆うフェード。
	std::unique_ptr<Fade> fade_;
};
