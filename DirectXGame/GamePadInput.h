#pragma once

#include <Windows.h>
#include <Xinput.h>
#include <math/Vector2.h>

// 今回の見下ろしゲーム用のXInput入力。mainで毎フレーム1回読み、各クラスは同じ結果を参照する。
class GamePadInput {
public:
	struct Frame {
		KamataEngine::Vector2 movement{}; // 左スティック。円形の遊びを除いた強さ0～1、上が+Z。
		KamataEngine::Vector2 ringDirection{}; // 右スティック。遊びの外側は単位方向、上が+Y。
		bool connected = false;
		bool disconnected = false; // 切断フレームだけtrue。溜めを誤発射せず中断するために使う。
		bool attackPressed = false;
		bool attackHeld = false;
		bool dodgePressed = false;
		bool ringPressed = false;
		bool ringHeld = false;
		bool cancelPressed = false;
		bool confirmPressed = false;
		bool confirmHeld = false; // 報酬画面を開いた瞬間のA押しっぱなしを除外する。
	};
	struct AttackButton { bool pressed = false; bool held = false; };

	static void Reset();
	static void Update(bool controlsEnabled = true); // 非アクティブ中も接続履歴だけ更新し、操作を渡さない。
	static const Frame& GetFrame() { return frame_; }
	static bool IsConfirmTriggered() { return frame_.confirmPressed; } // タイトル・クリア画面のAボタン。

	// 実機の読み込みと入力変換を分け、押下・長押し・切断を合成した状態でテストする。
	static Frame DecodeFrame(const XINPUT_STATE& current, bool connected, const XINPUT_STATE& previous, bool previousConnected);
	// SPACEとXを一つの攻撃ボタンとして扱い、片方を保持中のもう片方の押下では開始し直さない。
	static AttackButton CombineAttack(bool keyboardPressed, bool keyboardHeld, const Frame& pad, bool previouslyHeld);

private:
	static inline XINPUT_STATE previous_{};
	static inline bool previousConnected_ = false;
	static inline Frame frame_{};
};
