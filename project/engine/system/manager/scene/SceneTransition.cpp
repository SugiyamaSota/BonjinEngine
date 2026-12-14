#include "SceneTransition.h"
#include "SceneManager.h"
#include "math/MathConstants.h"
#include <algorithm>

namespace Bonjin {

void SceneTransition::Initialize() {
    Reset();
}

void SceneTransition::Reset() {
    CleanupEffects();
    phase_ = TransitionPhase::kIdle;
    timer_ = 0.0f;
    progress_ = 0.0f;
    shouldSwitchScene_ = false;
}

void SceneTransition::Start(const TransitionDesc& desc) {
    desc_ = desc;
    timer_ = 0.0f;
    progress_ = 0.0f;
    shouldSwitchScene_ = false;

    // 即時切り替え（演出なし）の場合
    if (desc_.outType == TransitionType::kNone && desc_.inType == TransitionType::kNone) {
        shouldSwitchScene_ = true;
        phase_ = TransitionPhase::kIdle;
        return;
    }

    // アウト演出がNoneの場合は直ちに待機/切り替えフェーズへ
    if (desc_.outType == TransitionType::kNone) {
        EnterPhase(TransitionPhase::kWait);
    } else {
        EnterPhase(TransitionPhase::kOut);
    }
}

void SceneTransition::EnterPhase(TransitionPhase nextPhase) {
    phase_ = nextPhase;
    timer_ = 0.0f;
    progress_ = 0.0f;

    auto sm = SceneManager::GetInstance();

    switch (phase_) {
    case TransitionPhase::kOut:
        // アウト演出の開始準備
        if (desc_.outType == TransitionType::kDigitalDissolve) {
            sm->AddPostEffect(PostEffect::kDigitalDissolve);
            sm->SetDissolveThreshold(1.0f); // 完全に表示された状態から開始
            sm->SetDissolveEdgeWidth(kTransitionDissolveEdgeWidth);
            sm->SetDissolveEdgeColor(desc_.edgeColor);
            sm->SetDissolveMode(desc_.dissolveMode);
        } else if (desc_.outType == TransitionType::kFadeBlack) {
            sm->AddPostEffect(PostEffect::kSimpleFade);
            sm->SetFadeAmount(1.0f);
        } else if (desc_.outType == TransitionType::kCRTShutDown) {
            sm->AddPostEffect(PostEffect::kCRTShutDown);
            sm->SetCRTShutDownProgress(0.0f);
        }
        break;

    case TransitionPhase::kWait:
        // アウト演出の完了。新シーン初期化（ExecuteSceneChange）の前に、旧アウト演出固有のエフェクトをクリーンアップ
        if (desc_.outType == TransitionType::kCRTShutDown) {
            sm->SetCRTShutDownProgress(0.0f);
            sm->RemovePostEffect(DirectXCommon::PostEffect::kCRTShutDown);
        }
        if (desc_.outType == TransitionType::kFadeBlack && desc_.inType != TransitionType::kFadeBlack) {
            sm->RemovePostEffect(DirectXCommon::PostEffect::kSimpleFade);
        }
        if (desc_.outType == TransitionType::kDigitalDissolve && desc_.inType != TransitionType::kDigitalDissolve) {
            sm->RemovePostEffect(DirectXCommon::PostEffect::kDigitalDissolve);
        }

        // 暗転状態の維持・シーン切り替え指示
        shouldSwitchScene_ = true;

        // イン演出のエフェクトをこの時点で有効化して真っ黒を維持する
        // （待機中はシーン描画がスキップされるため、未適用だとクリア色が露出する）
        if (desc_.inType == TransitionType::kDigitalDissolve) {
            AddPostEffectOnce(PostEffect::kDigitalDissolve);
            sm->SetDissolveThreshold(0.0f); // 完全暗転
        } else if (desc_.inType == TransitionType::kFadeBlack) {
            AddPostEffectOnce(PostEffect::kSimpleFade);
            sm->SetFadeAmount(0.0f);
        } else if (desc_.inType == TransitionType::kCustom || desc_.inType == TransitionType::kNone) {
            // イン演出がカスタム/なしでも、待機中にクリア色(青)が出ないよう黒で覆っておく
            // (ハイライトの無いGameSceneのように、シーン側が暗転を用意しない場合があるため)
            AddPostEffectOnce(PostEffect::kSimpleFade);
            sm->SetFadeAmount(0.0f);
            isWaitBlackoutAdded_ = true;
        }
        break;

    case TransitionPhase::kIn:
        // カスタムイン演出や演出なしの場合は即座に通常更新へ移行
        if (desc_.inType == TransitionType::kCustom || desc_.inType == TransitionType::kNone) {
            EnterPhase(TransitionPhase::kIdle);
            return;
        }

        // イン演出の開始準備
        if (desc_.inType == TransitionType::kDigitalDissolve) {
            AddPostEffectOnce(PostEffect::kDigitalDissolve);
            sm->SetDissolveThreshold(0.0f); // 真っ黒から実体化スタート
            sm->SetDissolveEdgeWidth(kTransitionDissolveEdgeWidth);
            sm->SetDissolveEdgeColor(desc_.edgeColor);
            sm->SetDissolveMode(desc_.dissolveMode);
        } else if (desc_.inType == TransitionType::kFadeBlack) {
            AddPostEffectOnce(PostEffect::kSimpleFade);
            sm->SetFadeAmount(0.0f); // 真っ黒から明るくスタート
        }
        break;

    case TransitionPhase::kIdle:
        // 待機中だけ付けた黒のフェードを外す (シーンが自分で外していても問題ない)
        if (isWaitBlackoutAdded_) {
            isWaitBlackoutAdded_ = false;
            sm->RemovePostEffect(DirectXCommon::PostEffect::kSimpleFade);
            sm->SetFadeAmount(1.0f);
        }
        CleanupEffects();
        break;
    }

    ApplyCurrentEffect();
}

void SceneTransition::Update(float deltaTime) {
    if (phase_ == TransitionPhase::kIdle) {
        return;
    }

    timer_ += deltaTime;

    switch (phase_) {
    case TransitionPhase::kOut: {
        float dur = (desc_.outDuration <= 0.0f) ? kEpsilon : desc_.outDuration;
        progress_ = std::clamp(timer_ / dur, 0.0f, 1.0f);
        ApplyCurrentEffect();

        if (progress_ >= 1.0f) {
            EnterPhase(TransitionPhase::kWait);
        }
        break;
    }

    case TransitionPhase::kWait: {
        float dur = desc_.waitDuration;
        if (dur <= 0.0f || timer_ >= dur) {
            if (desc_.inType == TransitionType::kNone || desc_.inType == TransitionType::kCustom) {
                EnterPhase(TransitionPhase::kIdle);
            } else {
                EnterPhase(TransitionPhase::kIn);
            }
        }
        break;
    }

    case TransitionPhase::kIn: {
        float dur = (desc_.inDuration <= 0.0f) ? kEpsilon : desc_.inDuration;
        progress_ = std::clamp(timer_ / dur, 0.0f, 1.0f);
        ApplyCurrentEffect();

        if (progress_ >= 1.0f) {
            EnterPhase(TransitionPhase::kIdle);
        }
        break;
    }

    case TransitionPhase::kIdle:
        break;
    }
}

void SceneTransition::ApplyCurrentEffect() {
    auto sm = SceneManager::GetInstance();

    if (phase_ == TransitionPhase::kOut) {
        if (desc_.outType == TransitionType::kDigitalDissolve || desc_.outType == TransitionType::kFadeBlack) {
            // 表示(1.0) -> 消失(0.0)
            sm->SetDissolveThreshold(1.0f - progress_);
        } else if (desc_.outType == TransitionType::kCRTShutDown) {
            // 0.0 -> 1.0
            sm->SetCRTShutDownProgress(progress_);
        }
    } else if (phase_ == TransitionPhase::kIn) {
        if (desc_.inType == TransitionType::kDigitalDissolve || desc_.inType == TransitionType::kFadeBlack) {
            // 消失(0.0) -> 表示(1.0)
            sm->SetDissolveThreshold(progress_);
        }
    }
}

void SceneTransition::AddPostEffectOnce(PostEffect effect) {
    auto sm = SceneManager::GetInstance();
    const auto& effects = sm->GetActiveEffects();
    if (std::find(effects.begin(), effects.end(), effect) == effects.end()) {
        sm->AddPostEffect(effect);
    }
}

void SceneTransition::CleanupEffects() {
    auto sm = SceneManager::GetInstance();
    if (desc_.inType != TransitionType::kCustom) {
        sm->RemovePostEffect(DirectXCommon::PostEffect::kDigitalDissolve);
        sm->RemovePostEffect(DirectXCommon::PostEffect::kSimpleFade);
        sm->SetDissolveThreshold(1.0f);
    }
    sm->RemovePostEffect(DirectXCommon::PostEffect::kCRTShutDown);
    sm->SetCRTShutDownProgress(0.0f);
}

} // namespace Bonjin
