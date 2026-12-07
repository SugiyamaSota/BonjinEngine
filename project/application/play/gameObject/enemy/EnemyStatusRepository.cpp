#include "EnemyStatusRepository.h"

#include <Windows.h>
#include <fstream>

#include "../../../externals/nlohmann/json.hpp"

namespace Bonjin {

namespace {

// JSON に書かれている項目だけを base に上書きする
EnemyStatus ReadStatus(const nlohmann::json& item, EnemyStatus base) {
	base.moveSpeed = item.value("moveSpeed", base.moveSpeed);
	base.chaseSpeedMultiplier = item.value("chaseSpeedMultiplier", base.chaseSpeedMultiplier);
	base.searchRadius = item.value("searchRadius", base.searchRadius);
	base.loseRadius = item.value("loseRadius", base.loseRadius);
	base.shootInterval = item.value("shootInterval", base.shootInterval);
	base.chargeTime = item.value("chargeTime", base.chargeTime);
	base.chargeRingScale = item.value("chargeRingScale", base.chargeRingScale);
	base.bulletSpeed = item.value("bulletSpeed", base.bulletSpeed);
	base.expReward = item.value("expReward", base.expReward);
	return base;
}

NoGravityEnemyStatus ReadNoGravityStatus(const nlohmann::json& item, NoGravityEnemyStatus base) {
	base.spawnHeight = item.value("spawnHeight", base.spawnHeight);
	base.floatSpeed = item.value("floatSpeed", base.floatSpeed);
	base.floatAmplitude = item.value("floatAmplitude", base.floatAmplitude);
	base.orbitRadius = item.value("orbitRadius", base.orbitRadius);
	base.orbitSpeed = item.value("orbitSpeed", base.orbitSpeed);
	return base;
}

} // namespace

EnemyStatusRepository* EnemyStatusRepository::GetInstance() {
	static EnemyStatusRepository instance;
	return &instance;
}

void EnemyStatusRepository::Load(const std::string& filePath) {
	std::ifstream file(filePath);
	if (!file.is_open()) {
		OutputDebugStringA(("[EnemyStatusRepository] Failed to open: " + filePath + "\n").c_str());
		return;
	}

	nlohmann::json root = nlohmann::json::parse(file, nullptr, false);
	if (root.is_discarded() || !root.is_object()) {
		OutputDebugStringA(("[EnemyStatusRepository] Invalid json: " + filePath + "\n").c_str());
		return;
	}

	statusTable_.clear();
	noGravityStatusTable_.clear();
	defaultStatus_ = {};
	defaultNoGravityStatus_ = {};

	// 1. 全種類共通の値
	if (root.contains("default") && root["default"].is_object()) {
		defaultStatus_ = ReadStatus(root["default"], defaultStatus_);
		defaultNoGravityStatus_ = ReadNoGravityStatus(root["default"], defaultNoGravityStatus_);
	}

	// 2. 種類ごとの値 ("default" の値に上書きする)
	for (const auto& [type, item] : root.items()) {
		if (type == "default" || !item.is_object()) {
			continue;
		}
		statusTable_[type] = ReadStatus(item, defaultStatus_);
		noGravityStatusTable_[type] = ReadNoGravityStatus(item, defaultNoGravityStatus_);
	}
}

EnemyStatus EnemyStatusRepository::GetStatus(const std::string& type) const {
	if (auto it = statusTable_.find(type); it != statusTable_.end()) {
		return it->second;
	}
	return defaultStatus_;
}

NoGravityEnemyStatus EnemyStatusRepository::GetNoGravityStatus(const std::string& type) const {
	if (auto it = noGravityStatusTable_.find(type); it != noGravityStatusTable_.end()) {
		return it->second;
	}
	return defaultNoGravityStatus_;
}

}
