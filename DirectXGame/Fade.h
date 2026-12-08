#pragma once
#include "KamataEngine.h"

class Fade 
{
public:
	// 自身が生成した全画面スプライトを解放する。
	~Fade();
	// 画面全体を覆う黒いスプライトを作る。
	void Initialize();

	// ゲーム内の経過秒数に応じて、黒の不透明度を変える。
	void Update();

	// 3D・UI描画のあとに呼び、最前面にフェードを重ねる。
	void Draw();
	
	// フェード終了判定
	bool IsFinished() const; 

public:

	// フェードの状態
	enum class Status
	{
		None,		// フェードなし
		FadeIn,		// フェードイン中
		FadeOut,	// フェードアウト中
	};

private:
	
	// 現在のフェードの状態
	Status status_ = Status::None;

	// このクラスが所有する描画用スプライト。
	KamataEngine::Sprite* sprite_ = nullptr;

	// フェードの持続時間
	float duration_ = 0.0f;
	// 経過時間カウンター
	float counter_ = 0.0f;

public:
	// フェード開始
	// duration は正の秒数を指定する。経過時間をゼロから開始する。
	void Start(Status status, float duration);

	// フェード停止
	// 描画と時間更新を停止する。スプライトの解放は行わない。
	void Stop();

};
