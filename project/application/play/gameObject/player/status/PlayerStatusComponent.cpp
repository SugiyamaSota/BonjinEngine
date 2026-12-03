#include "PlayerStatusComponent.h"

void PlayerStatusComponent::Initialize() {

    // 先にレベルと経験値を初期化もしくは引数から取得
    runtimeStatus_.level = 1;
    runtimeStatus_.exp = 0;

	// リポジトリから初期ステータスを取得
    UpdateStatusFromRepository();

	// ランタイムステータスを初期化
    runtimeStatus_.hp = baseStatus_.maxHp;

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
        runtimeStatus_.hp = baseStatus_.maxHp; // レベルアップ時全回復
    }

    return levelUp;
}

void PlayerStatusComponent::ApplyDamage(int damage) {
    runtimeStatus_.hp = (runtimeStatus_.hp > damage) ? runtimeStatus_.hp - damage : 0;
}

void PlayerStatusComponent::UpdateStatusFromRepository() {
    baseStatus_ = PlayerStatusRepository::GetInstance()->GetStatusByLevel(runtimeStatus_.level);
}