#pragma once
#include "../GameObject.h"
#include "../../mapchip/MapChipField.h"

class Player;

class Anchor : public GameObject {
public:
    // コンストラクタ
	Anchor(const Bonjin::Vector3& position, const Bonjin::Vector3& velocity, MapChipField* mapChipField, Player* player, Bonjin::Camera* camera);
	// デストラクタ
	~Anchor() = default;

	// 更新処理
	void Update() override;

	// 当たり判定メソッドを追加
	bool IsCollisionMap();

	bool IsStandBy() const { return isStandBy_; }
	void SetStandBy(bool flag) { isStandBy_ = flag; }

	float GetAngle() const { return worldTransform_.rotate.z; }

	bool IsInstantResolved() const { return isInstantResolved_; }
	void SetInstantResolved(bool flag) { isInstantResolved_ = flag; }

	// 衝突コールバックのオーバーライド
	void OnCollision(Collider* other) override;
	void OnCollision();

	// 敵に当たった位置を受け取る (当たっていなければ false)。1回読んだら消える
	bool ConsumeEnemyHit(Bonjin::Vector3& outPosition) {
		if (!hasEnemyHit_) {
			return false;
		}
		hasEnemyHit_ = false;
		outPosition = enemyHitPosition_;
		return true;
	}

private:
	// 親プレイヤーへの参照
	Player* player_ = nullptr;
	std::unique_ptr<Bonjin::Object3D> anchorModel_;

	// 当たり判定サイズ
	static inline const float kWidth = 1.0f;
	static inline const float kHeight = 1.0f;

	enum Corner {
		kRightBottom,
		kLeftBottom,
		kRightTop,
		kLeftTop,
		kNumCorner
	};

	// 角の座標を取得するヘルパーメソッド
	Bonjin::Vector3 CornerPosition(const Bonjin::Vector3& center, Corner corner);

	// 待機状態
	bool isStandBy_ = false;
	bool isInstantResolved_ = false;

	// 敵に当たったときの記録 (ヒットエフェクトは BattleController が出す)
	bool hasEnemyHit_ = false;
	Bonjin::Vector3 enemyHitPosition_{};
};
