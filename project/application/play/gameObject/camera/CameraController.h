#pragma once
#include "math/Struct.h"
#include "Camera.h"

class CameraController {
public:
	CameraController() = default;
	~CameraController() = default;

	/// <summary>
	/// 初期化
	/// </summary>
	/// <param name="camera">制御対象のカメラへのポインタ</param>
	/// <param name="initialTarget">初期ターゲット座標</param>
	void Initialize(Bonjin::Camera* camera, const Bonjin::Vector3& initialTarget);

	/// <summary>
	/// 更新
	/// </summary>
	/// <param name="destinationTarget">目的地のターゲット座標</param>
	/// <param name="deltaTime">経過時間</param>
	void Update(const Bonjin::Vector3& destinationTarget, float deltaTime);

	/// <summary>
	/// 補間なしで瞬時にターゲット座標を設定
	/// </summary>
	/// <param name="target">ターゲット座標</param>
	void SetTargetInstant(const Bonjin::Vector3& target);

	void SetLerpFactor(float factor) { lerpFactor_ = factor; }
	float GetLerpFactor() const { return lerpFactor_; }
	const Bonjin::Vector3& GetCurrentTarget() const { return currentTarget_; }
	Bonjin::Camera* GetCamera() const { return camera_; }

	/// <summary>
	/// カメラの距離（半径）を設定・取得・リセット
	/// </summary>
	void SetCameraRadius(float radius);
	float GetCameraRadius() const;
	void ResetCameraRadius();

	/// <summary>
	/// ImGuiでの編集用描画
	/// </summary>
	void DrawImGui();

private:
	Bonjin::Camera* camera_ = nullptr;
	Bonjin::Vector3 currentTarget_ = { 0.0f, 0.0f, 0.0f };

	bool isLerpEnabled_ = true;
	float lerpFactor_ = 5.0f; // 追従速度係数 (大きいほど素早く追従)
};
