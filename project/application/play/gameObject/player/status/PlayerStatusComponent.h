#pragma once
#include "PlayerStatusRepository.h"

struct PlayerRuntimeStatus {
	int level;
    int hp;
	int exp;
};

/// <summary>
/// プレイヤー個体のHP・レベル・経験値を管理するクラス
/// </summary>
class PlayerStatusComponent {
public:
    void Initialize();

    // 外部からのステータス取得用
	const PlayerStatusData& GetFinalStatus() const { return baseStatus_; }
	const PlayerRuntimeStatus& GetRuntimeStatus() const { return runtimeStatus_; }


    // 経験値獲得 (レベルアップしたら true を返す)
    bool GainExp(int amount);
    // ダメージ処理
    void ApplyDamage(int damage);
    // 死亡状態判定＆取得
    bool IsDead() const { return runtimeStatus_.hp <= 0; }


private:

    void UpdateStatusFromRepository();

	PlayerStatusData baseStatus_; // リポジトリから取得した基本ステータス
	PlayerRuntimeStatus runtimeStatus_; //  現在のステータス

    // バフを実装する場合、baseからruntimeの間にfinalstatusを挟む

};