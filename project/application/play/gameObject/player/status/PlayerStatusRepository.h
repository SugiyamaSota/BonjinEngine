#pragma once
#include <unordered_map>
#include <string>

struct PlayerStatusData {
	int maxHp = 3;
	int requiredExp = 100;
	float anchorRechargeTime = 3.0f;
	float moveSpeed = 0.15f;
	float dashSpeed = 0.25f;
};

// ステージのアイテムで得られるバフの強さ (1個拾うごとの量)
struct PlayerBuffParams {
	float speedRatePerStack = 0.1f;     // 移動・ダッシュの最高速度を +10% ずつ
	float rechargeRatePerStack = 0.85f; // アンカーの回復時間を x0.85 ずつ
	int maxHpPerStack = 1;              // 最大HPを +1 ずつ
};

// プレイヤーステータスのテーブルを管理するクラス
class PlayerStatusRepository
{
public:
	static PlayerStatusRepository* GetInstance();

	// 起動時に読み込み
	void Load(const std::string& filePath);

	// 指定したレベルのステータスを取得
	PlayerStatusData GetStatusByLevel(int level) const;

	// バフの強さを取得
	const PlayerBuffParams& GetBuffParams() const { return buffParams_; }

private:
	PlayerStatusRepository() = default;
	~PlayerStatusRepository() = default;

	// レベルをキーとしたステータスマップ
	std::unordered_map<int, PlayerStatusData> statusTable_;
	// デフォルトのステータス
	PlayerStatusData defaultStatus_ = {};
	// バフの強さ
	PlayerBuffParams buffParams_ = {};
};

