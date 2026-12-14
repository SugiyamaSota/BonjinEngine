#include "PlayerStatusComponent.h"
#include <cmath>

void PlayerStatusComponent::Initialize() {

    // 先にレベルと経験値を初期化もしくは引数から取得
    runtimeStatus_.level = 1;
    runtimeStatus_.exp = 0;

    // バフはステージごとにリセットする
    buffStacks_.fill(0);

	// リポジトリから初期ステータスを取得
    UpdateStatusFromRepository();

	// ランタイムステータスを初期化
    runtimeStatus_.hp = finalStatus_.maxHp;

}

bool PlayerStatusComponent::GainExp(int amount) {
    if (IsDead()) return false;

    runtimeStatus_.exp += amount;
    bool levelUp = false;

    while (runtimeStatus_.exp >= baseStatus_.requiredExp && baseStatus_.requiredExp > 0) {
        runtimeStatus_.exp -= baseStatus_.requiredExp;
        runtimeStatus_.level++;
        levelUp = true;
    }

    if (levelUp) {
        UpdateStatusFromRepository();
        runtimeStatus_.hp = finalStatus_.maxHp; // レベルアップ時全回復 (バフの分も含む)
    }

    return levelUp;
}

void PlayerStatusComponent::ApplyDamage(int damage) {
    runtimeStatus_.hp = (runtimeStatus_.hp > damage) ? runtimeStatus_.hp - damage : 0;
}

void PlayerStatusComponent::AddBuff(BuffType type) {
    if (type == BuffType::kCount) {
        return;
    }
    const int prevMaxHp = finalStatus_.maxHp;
    buffStacks_[static_cast<size_t>(type)]++;
    RecalculateFinalStatus();

    // 最大HPが増えた分だけ今のHPも増やす (拾ったのが分かるように)
    const int gainedMaxHp = finalStatus_.maxHp - prevMaxHp;
    if (gainedMaxHp > 0 && !IsDead()) {
        runtimeStatus_.hp += gainedMaxHp;
    }
}

void PlayerStatusComponent::UpdateStatusFromRepository() {
    baseStatus_ = PlayerStatusRepository::GetInstance()->GetStatusByLevel(runtimeStatus_.level);
    // レベルが変わってもバフは残す
    RecalculateFinalStatus();
}

void PlayerStatusComponent::RecalculateFinalStatus() {
    const PlayerBuffParams& params = PlayerStatusRepository::GetInstance()->GetBuffParams();
    finalStatus_ = baseStatus_;

    // 移動・ダッシュの最高速度 (個数に比例して上がる)
    const int speedStack = GetBuffStack(BuffType::kSpeedUp);
    const float speedRate = 1.0f + params.speedRatePerStack * static_cast<float>(speedStack);
    finalStatus_.moveSpeed *= speedRate;
    finalStatus_.dashSpeed *= speedRate;

    // アンカーの回復時間 (1個ごとに掛け算で短くなる。0にはならない)
    const int rechargeStack = GetBuffStack(BuffType::kRechargeUp);
    finalStatus_.anchorRechargeTime *= std::pow(params.rechargeRatePerStack, static_cast<float>(rechargeStack));

    // 最大HP
    finalStatus_.maxHp += params.maxHpPerStack * GetBuffStack(BuffType::kMaxHpUp);
}
