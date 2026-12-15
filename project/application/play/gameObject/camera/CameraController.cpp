#include "CameraController.h"
#include "vector.h"
#include "ImGuiManager.h"
#include "windows/WinApp.h"
#include <algorithm>
#include <cmath>

using namespace Bonjin;

void CameraController::Initialize(Camera* camera, const Vector3& initialTarget) {
	camera_ = camera;
	currentTarget_ = initialTarget;
	if (camera_) {
		camera_->SetTarget(currentTarget_);
	}
}

void CameraController::Update(const Vector3& destinationTarget, float deltaTime) {
	if (!camera_) return;

	if (isLerpEnabled_) {
		// フレームレートに依存しない線形補間
		// t = 1.0f - exp(-lerpFactor * deltaTime)
		float t = 1.0f - std::exp(-lerpFactor_ * deltaTime);
		// 念のためのクランプ
		if (t > 1.0f) t = 1.0f;
		if (t < 0.0f) t = 0.0f;

		currentTarget_ = Lerp(currentTarget_, ResolveDestination(destinationTarget), t);
	} else {
		// 補間なし（即時追従）
		currentTarget_ = ResolveDestination(destinationTarget);
	}

	camera_->SetTarget(currentTarget_);
}

void CameraController::SetFollowMode() {
	mode_ = Mode::kFollow;
	baseRadius_ = Camera::kDefaultRadius;
	ResetCameraRadius();
}

void CameraController::SetFixedMode(const Vector3& target, float radius) {
	mode_ = Mode::kFixed;
	fixedTarget_ = target;
	baseRadius_ = radius;
	ResetCameraRadius();
}

Vector3 CameraController::ResolveDestination(const Vector3& followTarget) const {
	return mode_ == Mode::kFixed ? fixedTarget_ : followTarget;
}

float CameraController::CalculateFitRadius(float width, float height) {
	// 縦の視野角から、距離1あたりに見える高さの半分を求める
	const float halfTan = std::tan(Camera::kDefaultFovY * 0.5f);
	const float aspect = static_cast<float>(WinApp::kClientWidth) / static_cast<float>(WinApp::kClientHeight);
	const float radiusForHeight = (height * 0.5f) / halfTan;
	const float radiusForWidth = (width * 0.5f) / (halfTan * aspect);
	return (std::max)(radiusForHeight, radiusForWidth);
}

void CameraController::SetTargetInstant(const Vector3& target) {
	currentTarget_ = target;
	if (camera_) {
		camera_->SetTarget(currentTarget_);
		camera_->Update(Camera::CameraType::kNormal);
	}
}

void CameraController::SetCameraRadius(float radius) {
	if (camera_) {
		camera_->SetRadius(radius);
		camera_->Update(Camera::CameraType::kNormal);
	}
}

float CameraController::GetCameraRadius() const {
	if (camera_) {
		return camera_->GetRadius();
	}
	return Camera::kDefaultRadius;
}

void CameraController::ResetCameraRadius() {
	if (camera_) {
		camera_->SetRadius(baseRadius_);
		camera_->Update(Camera::CameraType::kNormal);
	}
}

void CameraController::DrawImGui() {
#ifdef USE_IMGUI
	if (ImGui::TreeNode("Camera Controller")) {
		ImGui::Text("Mode: %s", mode_ == Mode::kFixed ? "Fixed" : "Follow");
		if (mode_ == Mode::kFixed) {
			ImGui::Text("Fixed Target: (%.2f, %.2f, %.2f)", fixedTarget_.x, fixedTarget_.y, fixedTarget_.z);
		}
		if (ImGui::DragFloat("Base Radius", &baseRadius_, 0.5f, 5.0f, 300.0f, "%.1f")) {
			ResetCameraRadius();
		}
		ImGui::Checkbox("Enable Lerp", &isLerpEnabled_);
		ImGui::SliderFloat("Lerp Factor (Speed)", &lerpFactor_, 0.1f, 20.0f, "%.1f");
		ImGui::Text("Current Target: (%.2f, %.2f, %.2f)", currentTarget_.x, currentTarget_.y, currentTarget_.z);
		if (ImGui::Button("Reset to Target Instant")) {
			if (camera_) {
				currentTarget_ = camera_->GetWorldPosition(); // またはプレイヤー位置へ強制設定するためのボタン
			}
		}
		ImGui::TreePop();
	}
#endif
}
