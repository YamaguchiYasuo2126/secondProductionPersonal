#include "GameScene.h"
#include "GameTime.h"
#include "GamePadInput.h"
#include "KamataEngine.h"
#include "SoundManager.h"
#include "TitleScene.h"
#include "ClearScene.h"

#include <Windows.h>
#include <memory>
#include <string_view>

// タイトル→ゲーム→クリア→タイトルのシーン遷移と、エンジンの寿命を管理する。
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR commandLine, _In_ int)
{
	using namespace KamataEngine;

	// 描画・入力・音声などを利用する前に、エンジンと時間管理を初期化する。
	KamataEngine::Initialize(L"斜め見下ろしアクション試作");
	GameTime::Initialize();
	GamePadInput::Reset();
	SoundManager::GetInstance()->Initialize();
	DirectXCommon* dxCommon = DirectXCommon::GetInstance();
	ImGuiManager* imguiManager = ImGuiManager::GetInstance();

	{
		// シーンをこのスコープで所有し、エンジン終了前に描画リソースを破棄する。
		std::unique_ptr<TitleScene> titleScene;
		std::unique_ptr<GameScene> gameScene;
		std::unique_ptr<ClearScene> clearScene;
		// --game はコマンドによる確認用。指定がなければタイトルから開始する。
		if (std::string_view(commandLine) == "--game")
		{
			gameScene = std::make_unique<GameScene>();
			gameScene->Initialize();
		}
		else if (std::string_view(commandLine) == "--clear")
		{
			// コマンドでクリア画面の背景・ロゴ・フェードを確認するための入口。
			clearScene = std::make_unique<ClearScene>();
			clearScene->Initialize();
		}
		else
		{
			titleScene = std::make_unique<TitleScene>();
			titleScene->Initialize();
		}
		while (true)
		{
			// 終了要求を確認しつつ、フレームの入力状態などをエンジン側で更新する。
			if (KamataEngine::Update())
			{
				break;
			}
			// 時間を確定してから、現在のシーンだけを更新する。
			GameTime::BeginFrame();
			// メニュー中も入力を読み続け、別ウィンドウの操作中はパッドの押下をゲームへ渡さない。
			GamePadInput::Update(GetForegroundWindow() == WinApp::GetInstance()->GetHwnd());
			imguiManager->Begin();
			if (titleScene)
			{
				titleScene->Update();
				if (titleScene->IsFinished())
				{
					// フェードアウト完了後、タイトルを解放してゲームを新規生成する。
					titleScene.reset();
					gameScene = std::make_unique<GameScene>();
					gameScene->Initialize();
				}
			}
			else if (gameScene)
			{
				gameScene->Update();
				if (gameScene->IsFinished())
				{
					// 最終報酬の確定で自動遷移する。次周回の入力待ちは行わない。
					gameScene.reset();
					clearScene = std::make_unique<ClearScene>();
					clearScene->Initialize();
				}
			}
			else if (clearScene)
			{
				clearScene->Update();
				if (clearScene->IsFinished())
				{
					clearScene.reset();
					titleScene = std::make_unique<TitleScene>();
					titleScene->Initialize();
				}
			}
			imguiManager->End();

			// 更新とは別に描画を開始し、シーンとデバッグ表示を描いて表示を確定する。
			dxCommon->PreDraw();
			if (titleScene) { titleScene->Draw(); }
			else if (gameScene) { gameScene->Draw(); }
			else if (clearScene) { clearScene->Draw(); }
			// タイトルとクリアは背景とロゴだけにし、デバッグ軸も重ねない。
			if (gameScene) { AxisIndicator::GetInstance()->Draw(); }
			imguiManager->Draw();
			dxCommon->PostDraw();
		}
	}

	// シーンが保持していた GPU リソースの解放後にエンジンを終了する。
	KamataEngine::Finalize();
	return 0;
}
