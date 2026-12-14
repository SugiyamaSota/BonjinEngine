#pragma once
#include <cstddef>
#include <optional>
#include <string>

/// <summary>
/// ステージに置かれたアイテムを拾うともらえるバフの種類 (そのステージ中ずっと効く)
/// </summary>
enum class BuffType {
	kSpeedUp,    // 移動・ダッシュの最高速度アップ
	kRechargeUp, // アンカーの回復時間短縮
	kMaxHpUp,    // 最大HPアップ (拾った分だけ今のHPも回復する)
	kCount,
};

inline constexpr size_t kBuffTypeCount = static_cast<size_t>(BuffType::kCount);

/// <summary>
/// objects.json の "type" の文字列からバフの種類へ (知らない文字列なら nullopt)
/// </summary>
inline std::optional<BuffType> BuffTypeFromString(const std::string& name) {
	if (name == "speedup") { return BuffType::kSpeedUp; }
	if (name == "recharge") { return BuffType::kRechargeUp; }
	if (name == "maxhp") { return BuffType::kMaxHpUp; }
	return std::nullopt;
}
