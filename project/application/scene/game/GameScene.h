#pragma once

#include "../interface/BaseScene.h"
#include "battle/BattleController.h"

class GameScene : public Bonjin::BaseScene<GameScene>
	{
	public:
		// --- オーバーライド関数 --- 
		virtual ~GameScene() = default;

		void Initialize(Bonjin::Camera* camera) override;

		void Unload() override;

		void Update(float deltaTime) override;

		void Draw() override;

		Bonjin::SceneType GetNextScene() const override;

		void DrawSceneImGui() override;

		const char* GetSceneName() const override {
			return "GameScene";
		}

		// ハイライト演出などのため、入場演出はカスタム（GameScene側で制御）
		Bonjin::TransitionType GetTransitionInType() const override { return Bonjin::TransitionType::kCustom; }
		bool HasCustomTransitionIn() const override { return true; }

		// フェーズから参照するアクセサ
		BattleController* GetBattleController() const { return battleController_.get(); }

	private:
		// --- ゲーム固有の変数 ---
		std::unique_ptr<BattleController> battleController_;
	};
