#include "NoGravityEnemy.h"
#include "ImGuiManager.h"
#include "time/Time.h"
#include "../../logic/Collision.h"
#include "../player/Player.h"
#include <cmath>
#include <numbers>
#include <algorithm>
#include <string>

namespace Bonjin {

void NoGravityEnemy::Initialize(Object3D* model, Camera* camera, const Vector3& position) {
	GameObjectInitConfig config;
	config.physicsType = PhysicsType::Linear; // 重力なし
	config.hasCollider = true;
	config.categoryAttr = kAttributeEnemy;
	config.collisionMask = kAttributePlayer | kAttributeAnchor;
	config.tag = "Enemy";

	Vector3 spawnPos = position;
	spawnPos.y += noGravityStatus_.spawnHeight; // 少し高めに出現させる

	BaseEnemy::Initialize(model, camera, spawnPos, config);

	floatingTimer_ = 0.0f;

	chaseAngle_ = 0.0f;
	orbitDirection_ = 1.0f;
	isChaseInitialized_ = false;
	minOrbitAngle_ = 0.0f;
	maxOrbitAngle_ = std::numbers::pi_v<float>;
	patrolBaseY_ = spawnPos.y;
}

void NoGravityEnemy::PatrolBehavior() {
	// 左右に移動 (moveSpeed が0ならその場でふわふわするだけ)
	velocity_ = MakePatrolVelocity();

	// サイン波でY座標をふわふわさせる
	float offset = std::sin(floatingTimer_ * noGravityStatus_.floatSpeed) * noGravityStatus_.floatAmplitude;
	worldTransform_.translate.y = patrolBaseY_ + offset;
}

void NoGravityEnemy::ChaseBehavior() {
	Vector3 playerPos = player_->GetWorldPosition();
	Vector3 myPos = GetWorldPosition();

	// 1. 初回の角度設定
	if (!isChaseInitialized_) {
		Vector3 diff = Subtract(myPos, playerPos);
		chaseAngle_ = std::atan2(diff.y, diff.x);
		// 角度を 0 ~ pi にクランプ
		chaseAngle_ = std::clamp(chaseAngle_, minOrbitAngle_, maxOrbitAngle_);
		isChaseInitialized_ = true;
	}

	// 2. 角度の更新
	chaseAngle_ += orbitDirection_ * noGravityStatus_.orbitSpeed * Bonjin::Time::kFixedDeltaTime;

	// 3. 限界角度に達したら反転
	if (chaseAngle_ >= maxOrbitAngle_) {
		chaseAngle_ = maxOrbitAngle_;
		orbitDirection_ = -1.0f;
	} else if (chaseAngle_ <= minOrbitAngle_) {
		chaseAngle_ = minOrbitAngle_;
		orbitDirection_ = 1.0f;
	}

	// 4. 目標座標の計算 (プレイヤーを中心とする円運動)
	Vector3 targetPos;
	targetPos.x = playerPos.x + noGravityStatus_.orbitRadius * std::cos(chaseAngle_);
	targetPos.y = playerPos.y + noGravityStatus_.orbitRadius * std::sin(chaseAngle_);
	targetPos.z = spawnPosition_.z;

	// 5. 速度ベクトルの設定
	Vector3 toTarget = Subtract(targetPos, myPos);
	float distToTarget = Length(toTarget);
	const float chaseSpeed = status_.moveSpeed * status_.chaseSpeedMultiplier;
	if (distToTarget > 0.05f && chaseSpeed > 0.0f) {
		velocity_ = Multiply(chaseSpeed, Normalize(toTarget));
	} else {
		velocity_ = Vector3(0.0f, 0.0f, 0.0f);
	}

	// 6. プレイヤーの方を向いて撃つ
	UpdateChaseAttack();
}

void NoGravityEnemy::UpdateMotion() {
	// 浮遊アニメーション (緩やかに傾く)
	floatingTimer_ += Bonjin::Time::kFixedDeltaTime;
	float param = std::sin(kPi * 2 * floatingTimer_ / 1.5f);
	worldTransform_.rotate.z = param * 0.1f;
}

void NoGravityEnemy::OnStartChase() {
	isChaseInitialized_ = false; // 追跡開始時に角度の初期設定を促す
}

void NoGravityEnemy::OnLoseChase() {
	isChaseInitialized_ = false;
	// 今の高さを基準にして、追跡前に向いていた方へ飛び出す
	patrolBaseY_ = worldTransform_.translate.y;
	velocity_ = MakePatrolVelocity();
}

void NoGravityEnemy::OnMapCollision(const CollisionMapInfo& collisionMapinfo) {
	GameObject::OnMapCollision(collisionMapinfo);

	// 壁に当たったら反転
	if (collisionMapinfo.isHitWall_ || collisionMapinfo.isHotTop_ || collisionMapinfo.isLandin_) {
		if (state_ == State::kPatrol) {
			lrDirection_ = (lrDirection_ == LRDirection::kRight) ? LRDirection::kLeft : LRDirection::kRight;
		} else if (state_ == State::kChase) {
			// 追従中は円運動の回転方向を反転
			orbitDirection_ *= -1.0f;
		}
	}
}

void NoGravityEnemy::DrawImGui(int index) {
#ifdef USE_IMGUI
	ImGui::PushID(index);
	const std::string nodeName = MakeImGuiNodeName("NoGravity Enemy", index);

	if (ImGui::TreeNode(nodeName.c_str())) {
		if (!isDead_) {
			Vector3 pos = GetWorldPosition();
			ImGui::Text("Position: (%.2f, %.2f, %.2f)", pos.x, pos.y, pos.z);

			if (player_) {
				Vector3 pPos = player_->GetWorldPosition();
				float dist = Length(Subtract(pPos, pos));
				ImGui::Text("Distance to Player: %.2f", dist);
			}

			DrawStatusImGui();

			// 空中の敵だけのパラメータ
			ImGui::SliderFloat("Float Amplitude", &noGravityStatus_.floatAmplitude, 0.0f, 2.0f, "%.2f");
			ImGui::SliderFloat("Float Speed", &noGravityStatus_.floatSpeed, 0.0f, 10.0f, "%.1f");
			ImGui::SliderFloat("Orbit Radius", &noGravityStatus_.orbitRadius, 1.0f, 10.0f, "%.1f");
			ImGui::SliderFloat("Orbit Speed", &noGravityStatus_.orbitSpeed, 0.1f, 5.0f, "%.1f");
		} else {
			ImGui::Text("Dead...");
		}
		ImGui::TreePop();
	}
	ImGui::PopID();
#else
	(void)index;
#endif
}

} // namespace Bonjin
