#pragma once
#include "EnemyStatus.h"
#include <string>
#include <unordered_map>

namespace Bonjin {

/// <summary>
/// 敵の種類ごとのステータスを JSON から読み込んで持っておくクラス
/// JSON の "default" に全種類共通の値を書き、種類ごとには違う値だけを書く
/// </summary>
class EnemyStatusRepository {
public:
	static EnemyStatusRepository* GetInstance();

	/// <summary>
	/// 起動時に読み込み (読めなかったときは C++ 側の初期値を使う)
	/// </summary>
	void Load(const std::string& filePath);

	/// <summary>
	/// 共通ステータスを取得 (JSON に無い種類なら "default" の値)
	/// </summary>
	EnemyStatus GetStatus(const std::string& type) const;

	/// <summary>
	/// 空中の敵のステータスを取得 (JSON に無い種類なら "default" の値)
	/// </summary>
	NoGravityEnemyStatus GetNoGravityStatus(const std::string& type) const;

private:
	EnemyStatusRepository() = default;
	~EnemyStatusRepository() = default;
	EnemyStatusRepository(const EnemyStatusRepository&) = delete;
	EnemyStatusRepository& operator=(const EnemyStatusRepository&) = delete;

	EnemyStatus defaultStatus_{};
	NoGravityEnemyStatus defaultNoGravityStatus_{};

	std::unordered_map<std::string, EnemyStatus> statusTable_;
	std::unordered_map<std::string, NoGravityEnemyStatus> noGravityStatusTable_;
};

}
