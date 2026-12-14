#pragma once
#include "../interface/BaseScene.h"
#include "../bonjin/BonjinEngine.h"

#include "TitleWorld.h"
#include "TitleUI.h"

#include <memory>

class TitleScene : public Bonjin::BaseScene<TitleScene>
{
public:
    virtual ~TitleScene() = default;

    void Initialize(Bonjin::Camera* camera) override;

    void Unload() override;

    void Update(float deltaTime) override;

    void Draw() override;
    void DrawImGui() override;

    Bonjin::SceneType GetNextScene() const override;

    const char* GetSceneName() const override
    {
        return "TitleScene";
    }

    Bonjin::TransitionType GetTransitionOutType() const override { return Bonjin::TransitionType::kCRTShutDown; }
    float GetTransitionOutDuration() const override { return 0.24f; }
    float GetTransitionWaitDuration() const override { return 0.50f; } // パチンコ風の息を呑む静寂のタメ（ブラックアウト）
    Bonjin::DissolveMode GetTransitionDissolveMode() const override { return Bonjin::DissolveMode::kRandom; }

    // --- フェーズから参照するアクセサ ---
    TitleWorld* GetWorld() const { return world_.get(); }
    TitleUI* GetUI() const { return ui_.get(); }
    Bonjin::Camera* GetCamera() const { return camera_; }
    uint32_t GetShutdownSEId() const { return shutdownSEId_; }

private:
    // --- 3D背景ワールド ---
    std::unique_ptr<TitleWorld> world_ = nullptr;

    // --- 2D UI / HUD ---
    std::unique_ptr<TitleUI> ui_ = nullptr;

    // --- タイマー ---
    float timer_ = 0.0f;

    uint32_t shutdownSEId_ = 0;
};
