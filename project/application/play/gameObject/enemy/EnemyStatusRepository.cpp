#include "EnemyStatusRepository.h"

#include <Windows.h>
#include <fstream>

#include "../../../externals/nlohmann/json.hpp"

namespace Bonjin {

namespace {

// JSON に書かれている項目だけを base に上書きしたものを返す
EnemyStatus ReadStatus(const nlohmann::json& item, const EnemyStatus& base) {
	EnemyStatus status = base;
	status.moveSpeed = item.value("moveSpeed", status.moveSpeed);
	status.chaseSpeedMultiplier = item.value("chaseSpeedMultiplier", status.chaseSpeedMultiplier);
	status.searchRadius = item.value("searchRadius", status.searchRadius);
	status.loseRadius = item.value("loseRadius", status.loseRadius);
	status.shootInterval = item.value("shootInterval", status.shootInterval);
	status.chargeTime = item.value("chargeTime", status.chargeTime);
	status.chargeRingScale = item.value("chargeRingScale", status.chargeRingScale);
	status.bulletSpeed = item.value("bulletSpeed", status.bulletSpeed);
	status.expReward = item.value("expReward", status.expReward);
	return status;
}

NoGravityEnemyStatus ReadNoGravityStatus(const nlohmann::json& item, const NoGravityEnemyStatus& base) {
	NoGravityEnemyStatus status = base;
	status.spawnHeight = item.value("spawnHeight", status.spawnHeight);
	status.floatSpeed = item.value("floatSpeed", status.floatSpeed);
	status.floatAmplitude = item.value("floatAmplitude", status.floatAmplitude);
	status.orbitRadius = item.value("orbitRadius", status.orbitRadius);
	status.orbitSpeed = item.value("orbitSpeed", status.orbitSpeed);
	return status;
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
