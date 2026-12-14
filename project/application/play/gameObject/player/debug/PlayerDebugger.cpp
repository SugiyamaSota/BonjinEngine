#include "PlayerDebugger.h"
#include "../Player.h"

#ifdef USE_IMGUI
#include "ImGuiManager.h"
#endif

using namespace Bonjin;

void PlayerDebugger::DrawImGui(Player& player) {
#ifdef USE_IMGUI
	DrawTransformInfo(player);
	ImGui::Separator();
	DrawStatusInfo(player);
	ImGui::Separator();
	DrawStatusButtons(player);
#else
	(void)player;
#endif
}

void PlayerDebugger::DrawTransformInfo(const Player& player) {
#ifdef USE_IMGUI
	const Vector3 pos = player.GetPosition();
	ImGui::Text("Position     : (%.2f, %.2f, %.2f)", pos.x, pos.y, pos.z);
	ImGui::Text("On Ground    : %s", player.IsOnGround() ? "true" : "false");

	// サイズ (GameObject の width_ / height_ から作られる AABB の大きさ)
	// (Player::GetAABB は const でないため、GameObject 側の const 版を明示して呼ぶ)
	const AABB aabb = player.GameObject::GetAABB();
	ImGui::Text("Size         : (%.2f, %.2f, %.2f)",
		aabb.max.x - aabb.min.x, aabb.max.y - aabb.min.y, aabb.max.z - aabb.min.z);

	// 当たり判定のサイズ (Collider に登録されている AABB の大きさ)
	if (const Collider* collider = player.GetCollider()) {
		const AABB& col = collider->GetAABB();
		ImGui::Text("Collision Size: (%.2f, %.2f, %.2f)",
			col.max.x - col.min.x, col.max.y - col.min.y, col.max.z - col.min.z);
	} else {
		ImGui::Text("Collision Size: (no collider)");
	}
#else
	(void)player;
#endif
}

void PlayerDebugger::DrawStatusInfo(const Player& player) {
#ifdef USE_IMGUI
	const PlayerStatusData& base = player.GetFinalStatus();
	const PlayerRuntimeStatus& runtime = player.GetRuntimeStatus();

	if (ImGui::TreeNodeEx("Base Status", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::Text("Max HP              : %d", base.maxHp);
		ImGui::Text("Required Exp        : %d", base.requiredExp);
		ImGui::Text("Anchor Recharge Time: %.2f s", base.anchorRechargeTime);
		ImGui::Text("Move Speed          : %.3f", base.moveSpeed);
		ImGui::Text("Dash Speed          : %.3f", base.dashSpeed);
		ImGui::TreePop();
	}

	if (ImGui::TreeNodeEx("Runtime Status", ImGuiTreeNodeFlags_DefaultOpen)) {
		ImGui::Text("Level: %d", runtime.level);
		ImGui::Text("HP   : %d / %d", runtime.hp, base.maxHp);
		ImGui::Text("Exp  : %d / %d", runtime.exp, base.requiredExp);
		ImGui::Text("Dead : %s", player.IsDead() ? "true" : "false");
		ImGui::TreePop();
	}
#else
	(void)player;
#endif
}

void PlayerDebugger::DrawStatusButtons(Player& player) {
#ifdef USE_IMGUI
	const PlayerStatusData& base = player.GetFinalStatus();
	const PlayerRuntimeStatus& runtime = player.GetRuntimeStatus();

	// 次のレベルまでに必要な残り経験値を与えて、ちょうど1レベル上げる
	if (ImGui::Button("Level Up (+1)")) {
		const int remaining = base.requiredExp - runtime.exp;
		if (remaining > 0) {
			player.GainExp(remaining);
		}
	}

	// 経験値を指定して獲得
	ImGui::SetNextItemWidth(120.0f);
	ImGui::InputInt("##ExpAmount", &expAmount_);
	if (expAmount_ < 0) {
		expAmount_ = 0;
	}
	ImGui::SameLine();
	if (ImGui::Button("Gain Exp")) {
		player.GainExp(expAmount_);
	}

	// ダメージ
	if (ImGui::Button("Damage (1)")) {
		player.ApplyDamage(1);
	}
	ImGui::SameLine();
	if (ImGui::Button("HP -> 0")) {
		if (runtime.hp > 0) {
			player.ApplyDamage(runtime.hp);
		}
	}
#else
	(void)player;
#endif
}
