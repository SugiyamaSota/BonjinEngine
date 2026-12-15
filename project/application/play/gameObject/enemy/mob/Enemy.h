#pragma once
#include "../BaseEnemy.h"

/// <summary>
/// 地上の敵 (重力あり。巡回中は歩き、追跡中は立ち止まって撃つ)
/// </summary>
class Enemy : public BaseEnemy {
public:
    explicit Enemy(const EnemyStatus& status) : BaseEnemy(status) {}

    /// <summary>
    /// 初期化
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
    void OnLoseChase() override;
    Bonjin::Vector4 GetBaseColor() const override { return { 0.3f, 0.2f, 0.2f, 1.0f }; }        // グレーがかった赤
    Bonjin::Vector4 GetChargeRingColor() const override { return { 1.0f, 0.0f, 0.0f, 0.5f }; }  // 赤の半透明
};
