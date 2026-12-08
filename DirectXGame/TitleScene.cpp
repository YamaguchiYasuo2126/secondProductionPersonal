#include "TitleScene.h"

#include "GamePadInput.h"
#include "GameTime.h"
#include "SoundManager.h"


using namespace KamataEngine;

TitleScene::~TitleScene()
{
	delete backgroundSprite_;
	delete titleLogoSprite_;
}

void TitleScene::Initialize()
{
	GameTime::SetTimeScale(1.0f);
	// 仮背景の色はこの値で調整する。3Dモデル・カメラはタイトルでは生成しない。
	backgroundSprite_ = Sprite::Create(TextureManager::Load("white1x1.png"), {0.0f, 0.0f});
	backgroundSprite_->SetSize({static_cast<float>(WinApp::kWindowWidth), static_cast<float>(WinApp::kWindowHeight)});
	backgroundSprite_->SetColor({0.06f, 0.12f, 0.22f, 1.0f});
	const uint32_t titleTexture = TextureManager::Load("UI/Title.png");
	titleLogoSprite_ = Sprite::Create(titleTexture, {240.0f, 226.5f});
	titleLogoSprite_->SetSize({800.0f, 267.0f});

	fade_ = std::make_unique<Fade>();
	fade_->Initialize();
	fade_->Start(Fade::Status::FadeIn, kFadeDuration);
	phase_ = Phase::kFadeIn;
	finished_ = false;
}

void TitleScene::Update()
{
	fade_->Update();
	// 表示段階に応じて入力受付とシーン終了通知を切り替える。
	switch (phase_)
	{
	case Phase::kFadeIn:
		if (fade_->IsFinished()) { phase_ = Phase::kMain; }
		break;
	case Phase::kMain:
		if (GetForegroundWindow() == WinApp::GetInstance()->GetHwnd() &&
			(Input::GetInstance()->TriggerKey(DIK_SPACE) || GamePadInput::IsConfirmTriggered()))
		{
			SoundManager::GetInstance()->PlaySE(SoundEffect::kDecision);
			fade_->Start(Fade::Status::FadeOut, kFadeDuration);
			phase_ = Phase::kFadeOut;
		}
		break;
	case Phase::kFadeOut:
		if (fade_->IsFinished()) { finished_ = true; }
		break;
	}
}

void TitleScene::Draw()
{
	Sprite::PreDraw();
	backgroundSprite_->Draw();
	titleLogoSprite_->Draw();
	Sprite::PostDraw();
	fade_->Draw();
}
