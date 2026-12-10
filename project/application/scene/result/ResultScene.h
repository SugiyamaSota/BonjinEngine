#pragma once
#include "../interface/BaseScene.h"
#include "../bonjin/BonjinEngine.h"
#include "TextSprite.h"
#include <memory>

class ResultScene : public Bonjin::BaseScene<ResultScene> {
public:
	virtual ~ResultScene() = default;

	void Initialize(Bonjin::Camera* camera) override;
	void Unload() override;
	void Update(float deltaTime) override;
	void Draw() override;
	Bonjin::SceneType GetNextScene() const override;
	const char* GetScenename() const override { return "ResultScene"; }

	// フェードイン・フェードアウトはシンプルな暗転（SimpleFade）
	Bonjin::TransitionType GetTransitionInType() const override { return Bonjin::TransitionType::kFadeBlack; }
	float GetTransitionInDuration() const override { return 0.6f; }
	Bonjin::TransitionType GetTransitionOutType() const override { return Bonjin::TransitionType::kFadeBlack; }
	float GetTransitionOutDuration() const override { return 0.6f; }

	// クリア / ゲームオーバー状態の設定
	static void SetIsClear(bool isClear) { isClear_ = isClear; }
	static bool IsClear() { return isClear_; }

private:
	static inline bool isClear_ = true;

	std::unique_ptr<Bonjin::Sprite> background_ = nullptr; // 全画面の黒背景
	std::unique_ptr<Bonjin::TextSprite> gameClearText_ = nullptr;
	std::unique_ptr<Bonjin::TextSprite> gameOverText_ = nullptr;
	std::unique_ptr<Bonjin::TextSprite> spaceToTitleText_ = nullptr;
	float timer_ = 0.0f;
};
