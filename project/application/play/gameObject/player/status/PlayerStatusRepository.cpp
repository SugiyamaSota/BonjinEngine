#include "PlayerStatusRepository.h"

#include<fstream>

#include "../../../externals/nlohmann/json.hpp"

PlayerStatusRepository* PlayerStatusRepository::GetInstance() {
	static PlayerStatusRepository instance;
	return &instance;
}

void PlayerStatusRepository::Load(const std::string& filePath) {
	std::ifstream file(filePath);
	if (!file.is_open()) {
		return;
	}

	nlohmann::json jsonData;
	file >> jsonData;

	statusTable_.clear();

	// レベルに関係ない共通ステータス
	PlayerStatusData common{};
	if (jsonData.contains("base") && jsonData["base"].is_object()) {
		const auto& base = jsonData["base"];
		common.moveSpeed = base.value("move_speed", common.moveSpeed);
		common.dashSpeed = base.value("dash_speed", common.dashSpeed);
	}
	defaultStatus_ = common;

	// アイテムで得られるバフの強さ
	buffParams_ = {};
	if (jsonData.contains("buffs") && jsonData["buffs"].is_object()) {
		const auto& buffs = jsonData["buffs"];
		buffParams_.speedRatePerStack = buffs.value("speed_rate_per_stack", buffParams_.speedRatePerStack);
		buffParams_.rechargeRatePerStack = buffs.value("recharge_rate_per_stack", buffParams_.rechargeRatePerStack);
		buffParams_.maxHpPerStack = buffs.value("max_hp_per_stack", buffParams_.maxHpPerStack);
	}

	// JSON配列をループ処理 (レベルごとのステータス)
	if (jsonData.contains("status_table") && jsonData["status_table"].is_array()) {
		for (const auto& item : jsonData["status_table"]) {
			int level = item.value("level", 1);
			PlayerStatusData status = common; // 共通値を引き継ぐ
			status.maxHp = item.value("maxHp", status.maxHp);
			status.requiredExp = item.value("requiredExp", status.requiredExp);
			status.anchorRechargeTime = item.value("anchor_recharge_time", status.anchorRechargeTime);

			statusTable_[level] = status;
		}
	}
}

PlayerStatusData PlayerStatusRepository::GetStatusByLevel(int level) const {
	auto it = statusTable_.find(level);
	if (it != statusTable_.end()) {
		return it->second;
	}
	return defaultStatus_;
}