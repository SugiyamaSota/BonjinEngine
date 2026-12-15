#include "EnemyFactory.h"
#include "mob/Enemy.h"
#include "mob/EnemyStatusRepository.h"
#include "mob/NoGravityEnemy.h"
#include <Windows.h>
#include <functional>
#include <unordered_map>

using namespace Bonjin;

namespace {

// enemy_status.json のキー
const char* const kWalkingEnemyKey = "enemy";
const char* const kNoGravityEnemyKey = "nogravityenemy";

std::unique_ptr<BaseEnemy> CreateWalkingEnemy() {
	const auto* repository = EnemyStatusRepository::GetInstance();
	return std::make_unique<Enemy>(repository->GetStatus(kWalkingEnemyKey));
}

std::unique_ptr<BaseEnemy> CreateNoGravityEnemy() {
	const auto* repository = EnemyStatusRepository::GetInstance();
	return std::make_unique<NoGravityEnemy>(
		repository->GetStatus(kNoGravityEnemyKey),
		repository->GetNoGravityStatus(kNoGravityEnemyKey));
}

} // namespace

std::unique_ptr<BaseEnemy> EnemyFactory::Create(const std::string& type) {
	using Creator = std::function<std::unique_ptr<BaseEnemy>()>;
	// マップに書かれた種類の名前 -> 作り方 (別名もここで同じ作り方に寄せる)
	static const std::unordered_map<std::string, Creator> kCreators = {
		{ "enemy",          CreateWalkingEnemy },
		{ "normalenemy",    CreateWalkingEnemy },
		{ "nogravityenemy", CreateNoGravityEnemy },
		{ "E2",             CreateNoGravityEnemy },
	};

	if (auto it = kCreators.find(type); it != kCreators.end()) {
		return it->second();
	}
	OutputDebugStringA(("[EnemyFactory] Unknown enemy type: " + type + " (use walking enemy)\n").c_str());
	return CreateWalkingEnemy();
}
