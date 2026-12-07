#pragma once

namespace Bonjin {

/// <summary>
/// 全ての敵に共通のステータス
/// </summary>
struct EnemyStatus {
	// 移動
	float moveSpeed = 0.0f;            // 巡回中の移動速度 (1フレームの移動量)。0なら動かない
	float chaseSpeedMultiplier = 1.5f; // 追跡中の移動速度の倍率 (追跡中に動く敵だけ使う)

	// 索敵
	float searchRadius = 5.0f;         // この距離以内でプレイヤーが見えたら追跡を始める
	float loseRadius = 12.0f;          // この距離より離れたら追跡をやめる

	// 攻撃
	float shootInterval = 2.0f;        // 撃ってから次のチャージを始めるまでの時間 (秒)
	float chargeTime = 0.75f;          // チャージにかかる時間 (秒)
	float chargeRingScale = 3.0f;      // チャージリングの最初の大きさ
	float bulletSpeed = 0.15f;         // 弾の速さ (1フレームの移動量)

	// 報酬
	int expReward = 30;                // 倒したときにもらえる経験値
};

/// <summary>
/// 空中の敵 (NoGravityEnemy) だけが使うステータス
/// </summary>
struct NoGravityEnemyStatus {
	float spawnHeight = 1.0f;          // マップチップの中心からどれだけ高く出現するか
	float floatSpeed = 3.0f;           // ふわふわ動く速度
	float floatAmplitude = 0.4f;       // ふわふわ揺れる振幅
	float orbitRadius = 4.0f;          // 追跡中にプレイヤーのまわりを回る半径
	float orbitSpeed = 1.2f;           // 追跡中に回る速さ (ラジアン/秒)
};

}
