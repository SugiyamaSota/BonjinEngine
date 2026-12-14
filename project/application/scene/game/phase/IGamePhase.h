#pragma once

#include "../../engine/interface/BaseScene.h"

class GameScene;

/// <summary>
/// GameSceneのフェーズ基底インターフェース
/// </summary>
using IGamePhase = Bonjin::IScenePhase<GameScene>;
