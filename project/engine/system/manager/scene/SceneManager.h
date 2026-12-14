#pragma once
#include"BonjinEngine.h"
#include <map>
#include <memory>
#include <vector>

#include"../interface/IScene.h"
#include "SceneTransition.h"
#include "PostEffectTypes.h"

namespace Bonjin
{

    class SceneManager {
    public:
        // シングルトン化 (エンジンの中核なので)
        static SceneManager* GetInstance();
        void Finalize();

    public:
        //
        void Initialize();
        // 💡 全シーンを登録
        void AddScene(const SceneType& type, std::unique_ptr<IScene> scene);

        // 💡 エンジンのループから呼ばれる更新関数
        void Update(float deltaTime);

        // 💡 エンジンのループから呼ばれる描画関数
        void Draw();

		void DrawImGui();

        // 💡 シーン切り替えロジック
        void ChangeScene(const SceneType& nextSceneType);
        void RequestSceneChange(const SceneType& nextSceneType);
        void RequestSceneChange(const SceneType& nextSceneType, const TransitionDesc& desc);
        void StartTransition(const TransitionDesc& desc);
        void RestartCurrentScene();
        void RequestSceneRestart();

        // トランジション状態
        bool IsTransitionActive() const;
        SceneTransition* GetTransition() const { return transition_.get(); }

        Camera* GetCamera() const { return camera_.get(); }

        void SetPostEffect(PostEffect effect);
        PostEffect GetPostEffect() const;
        void ClearPostEffects();
        void ResetPostEffects();
        void AddPostEffect(PostEffect effect);
        void RemovePostEffect(PostEffect effect);
        void SetActiveEffects(const std::vector<PostEffect>& effects);
        const std::vector<PostEffect>& GetActiveEffects() const;
        void SetFullScreenGray(bool isGray);
        bool IsFullScreenGray() const;
        void SetFullScreenVignette(bool isVignette);
        bool IsFullScreenVignette() const;
        void SetFullScreenVignetteColor(const Vector3& color);
        Vector3 GetFullScreenVignetteColor() const;
        void SetFullScreenVignetteScale(float scale);
        float GetFullScreenVignetteScale() const;
        void SetFullScreenVignettePower(float power);
        float GetFullScreenVignettePower() const;
        void SetRadialBlurCenter(const Vector2& center);
        Vector2 GetRadialBlurCenter() const;
        void SetRadialBlurWidth(float blurWidth);
        float GetRadialBlurWidth() const;
        void SetDissolveThreshold(float threshold);
        float GetDissolveThreshold() const;
        void SetFadeAmount(float amount);
        float GetFadeAmount() const;
        void SetDissolveEdgeColor(const Vector3& color);
        Vector3 GetDissolveEdgeColor() const;
        void SetDissolveEdgeWidth(float width);
        float GetDissolveEdgeWidth() const;
        void SetDissolveMode(DissolveMode mode);
        DissolveMode GetDissolveMode() const;
        void SetNoiseAlpha(float alpha);
        float GetNoiseAlpha() const;
        void SetHSVHueShift(float hueShift);
        float GetHSVHueShift() const;
        void SetHSVSaturationMultiplier(float satMult);
        float GetHSVSaturationMultiplier() const;
        void SetHSVValueMultiplier(float valMult);
        float GetHSVValueMultiplier() const;
        void SetCRTShutDownProgress(float progress);
        float GetCRTShutDownProgress() const;

        IScene* GetCurrentScene() const { return currentScene_; }
        const std::map<SceneType, std::unique_ptr<IScene>>& GetScenes() const { return scenes_; }
        bool HasPendingSceneChange() const { return hasPendingSceneChange_; }

    private:

        // シングルトン関連の禁止
        SceneManager() = default;
        ~SceneManager() = default;

        // 💡 現在アクティブなシーン
        IScene* currentScene_ = nullptr;
        // 💡 登録されたすべてのシーンを保持するマップ
        std::map<SceneType, std::unique_ptr<IScene>> scenes_;
        bool hasPendingSceneChange_ = false;
        bool hasPendingSceneRestart_ = false;
        SceneType pendingSceneType_ = "TitleScene";
        std::unique_ptr<Camera> camera_ = nullptr;
        std::unique_ptr<SceneTransition> transition_ = nullptr;

        void ExecuteSceneChange(const SceneType& nextSceneType);
    };

}
