#pragma once
#include "PlayerStatusRepository.h"
#include "../../item/BuffType.h"
#include <array>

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
	// バフ込みのステータス
	const PlayerStatusData& GetFinalStatus() const { return finalStatus_; }
	const PlayerRuntimeStatus& GetRuntimeStatus() const { return runtimeStatus_; }

    // バフを1つ追加する (ステージ中ずっと効く。同じ種類は重ねがけ)
    void AddBuff(BuffType type);
    // その種類のバフを何個持っているか
    int GetBuffStack(BuffType type) const { return buffStacks_[static_cast<size_t>(type)]; }

    // 経験値獲得 (レベルアップしたら true を返す)
    bool GainExp(int amount);
    // ダメージ処理
    void ApplyDamage(int damage);
    // 死亡状態判定＆取得
    bool IsDead() const { return runtimeStatus_.hp <= 0; }


private:

    void UpdateStatusFromRepository();

	PlayerStatusData baseStatus_; // リポジトリから取得した基本ステータス
	PlayerStatusData finalStatus_; // baseStatus_ にバフを掛けたステータス
	PlayerRuntimeStatus runtimeStatus_; //  現在のステータス

    // 種類ごとのバフの個数
    std::array<int, kBuffTypeCount> buffStacks_{};

    // baseStatus_ と buffStacks_ から finalStatus_ を作り直す
    void RecalculateFinalStatus();

};