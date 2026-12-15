#pragma once
#include "../BaseEnemy.h"

/// <summary>
/// 空中の敵 (重力なし。巡回中はふわふわ飛び、追跡中はプレイヤーのまわりを円を描いて回りながら撃つ)
/// </summary>
class NoGravityEnemy : public BaseEnemy {
public:
    NoGravityEnemy(const EnemyStatus& status, const NoGravityEnemyStatus& noGravityStatus)
        : BaseEnemy(status), noGravityStatus_(noGravityStatus) {}

    /// <summary>
    /// 初期化 (positionはマップチップの中心。少し高めに出現する)
    /// </summary>
    void Initialize(Bonjin::Object3D* model, Bonjin::Camera* camera, const Bonjin::Vector3& position) override;

    /// <summary>
    /// ImGui描画処理
    /// </summary>
    void DrawImGui(int index) override;

protected:
    void OnMapCollision(const CollisionMapInfo& collisionMapinfo) override;

    void PatrolBehavior() override;
    void ChaseBehavior() override;
    void UpdateMotion() override;
    void OnStartChase() override;
    void OnLoseChase() override;
    Bonjin::Vector4 GetBaseColor() const override { return { 0.2f, 0.3f, 0.5f, 1.0f }; }        // 青みがかった色
    Bonjin::Vector4 GetChargeRingColor() const override { return { 0.0f, 0.5f, 1.0f, 0.5f }; }  // 青の半透明

private:
    // 空中の敵だけのステータス (JSON から読んだ値)
    NoGravityEnemyStatus noGravityStatus_;

    // ふわふわ浮遊運動用
    float floatingTimer_ = 0.0f;
    float patrolBaseY_ = 0.0f; // パトロール時の基準Y座標

    // 円運動追跡用
    float chaseAngle_ = 0.0f;          // 現在の角度
    float orbitDirection_ = 1.0f;      // 回転方向 (1.0f: 反時計回り, -1.0f: 時計回り)
    bool isChaseInitialized_ = false;  // 追跡開始時の初期角度設定用フラグ

    // 円運動の角度の範囲
    float minOrbitAngle_ = 0.0f;       // 最小角度制限 (真右)
    float maxOrbitAngle_ = 3.14159f;   // 最大角度制限 (真左)
};
