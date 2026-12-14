#pragma once

#include "../../engine/interface/BaseScene.h"

class TutorialScene;

/// <summary>
/// TutorialSceneのフェーズ基底インターフェース
/// </summary>
using ITutorialPhase = Bonjin::IScenePhase<TutorialScene>;
