#pragma once
#include "../GameObject.h"
#include "BuffType.h"
#include "Object3D.h"
#include <memory>

namespace Bonjin { class Camera; }

/// <summary>
/// ステージに置かれた、拾うとバフがもらえるアイテム
/// 拾われたら IsCollected() が true になる (消すのは BattleController)
/// </summary>
class BuffItem : public GameObject {
public:
	/// <summary>
	/// 初期化 (positionはマップチップの中心)
	/// </summary>
	void Initialize(Bonjin::Camera* camera, const Bonjin::Vector3& position, BuffType type);

	/// <summary>
	/// 更新 (当たり判定・回転とふわふわの見た目)
	/// </summary>
	void Update(float deltaTime);

	void Draw() const override;

	BuffType GetBuffType() const { return type_; }
	bool IsCollected() const { return isCollected_; }
	// プレイヤーが拾ったときに呼ぶ (同じフレームで二重に拾われないようにする)
	void Collect() { isCollected_ = true; }

	// 種類ごとの色
	static Bonjin::Vector4 GetBuffColor(BuffType type);

private:
	// 引数なしの GameObject::Update() は見た目の上書きをしないので、外から呼べないようにする
	using GameObject::Update;

	std::unique_ptr<Bonjin::Object3D> itemModel_;
	// 見た目の配置 (回転・上下に揺れる。当たり判定は置いた位置のまま)
	Bonjin::WorldTransform modelTransform_{};
	Bonjin::Vector3 basePosition_{};

	BuffType type_ = BuffType::kSpeedUp;
	bool isCollected_ = false;
	float time_ = 0.0f;

	static inline const float kColliderSize = 1.4f;
	static inline const float kModelScale = 0.45f;
	static inline const float kSpinSpeed = 2.0f;   // 回転の速さ (ラジアン/秒)
	static inline const float kFloatHeight = 0.25f; // 上下に揺れる幅
	static inline const float kFloatSpeed = 2.5f;   // 上下に揺れる速さ (ラジアン/秒)
};
