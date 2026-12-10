#include "ResultScene.h"
#include "phase/FadeIn.h"
#include "SceneManager.h"
#include "windows/WinApp.h"
#include <cmath>

using namespace Bonjin;

void ResultScene::Initialize(Camera* camera) {
	currentSceneType_ = "ResultScene";
	nextSceneType_ = currentSceneType_;
	camera_ = camera;
	timer_ = 0.0f;

	// 前シーンのポストエフェクト（ビネット等）を残さない
	SceneManager::GetInstance()->SetFullScreenVignette(false);

	// 全画面の黒背景
	background_ = std::make_unique<Sprite>();
	background_->Initialize("default.png");
	background_->SetSize({ float(WinApp::kClientWidth), float(WinApp::kClientHeight) });
	background_->SetTranslate({ 0.0f, 0.0f });
	background_->SetColor({ 0.0f, 0.0f, 0.0f, 1.0f });

	// 「GameClear」テキストスプライトの生成（金色・明るい黄色）
	gameClearText_ = std::make_unique<TextSprite>();
	gameClearText_->Initialize();
	gameClearText_->SetAnchor({ 0.5f, 0.5f, 0.0f });
	gameClearText_->SetText(L"GameClear", 80, RGB(255, 215, 0));
	gameClearText_->SetTranslate({ WinApp::kClientCenterX, 260.0f });

	// 「GameOver」テキストスプライトの生成（赤色）
	gameOverText_ = std::make_unique<TextSprite>();
	gameOverText_->Initialize();
	gameOverText_->SetAnchor({ 0.5f, 0.5f, 0.0f });
	gameOverText_->SetText(L"GameOver", 80, RGB(235, 60, 60));
	gameOverText_->SetTranslate({ WinApp::kClientCenterX, 260.0f });

	// タイトルへ戻る案内「SpaceToTitle」
	spaceToTitleText_ = std::make_unique<TextSprite>();
	spaceToTitleText_->Initialize();
	spaceToTitleText_->SetAnchor({ 0.5f, 0.5f, 0.0f });
	spaceToTitleText_->SetText(L"SpaceToTitle", 36, RGB(220, 220, 220));
	spaceToTitleText_->SetTranslate({ WinApp::kClientCenterX, 480.0f });

	// 初期フェーズを設定
	ChangePhase(std::make_unique<ResultPhase::FadeIn>());
}

void ResultScene::Unload() {
	if (currentPhase_) {
		currentPhase_->Exit(this);
		currentPhase_.reset();
	}

	background_.reset();
	gameClearText_.reset();
	gameOverText_.reset();
	spaceToTitleText_.reset();
}

void ResultScene::Update(float deltaTime) {
	timer_ += deltaTime;

	if (background_) {
		background_->Update();
	}

	// 結果に応じたテキストの更新
	if (isClear_) {
		if (gameClearText_) {
			gameClearText_->Update();
		}
	} else {
		if (gameOverText_) {
			gameOverText_->Update();
		}
	}

	if (spaceToTitleText_) {
		// 点滅演出
		float alpha = 0.5f + 0.5f * std::sin(timer_ * 4.0f);
		spaceToTitleText_->SetColor({ 1.0f, 1.0f, 1.0f, alpha });
		spaceToTitleText_->Update();
	}

	if (currentPhase_) {
		currentPhase_->Update(this, deltaTime);
	}
}

void ResultScene::Draw() {
	if (background_) {
		background_->Draw();
	}

	if (isClear_) {
		if (gameClearText_) {
			gameClearText_->Draw();
		}
	} else {
		if (gameOverText_) {
			gameOverText_->Draw();
		}
	}

	if (spaceToTitleText_) {
		spaceToTitleText_->Draw();
	}
}

SceneType ResultScene::GetNextScene() const {
	return nextSceneType_;
}
