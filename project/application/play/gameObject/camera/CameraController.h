#pragma once
#include "math/Struct.h"
#include "Camera.h"

class CameraController {
public:
	/// <summary>
	/// カメラがどこを見るか
	/// </summary>
	enum class Mode {
		kFollow, // 渡された位置 (ふだんはプレイヤー) を追う
		kFixed,  // 決めた位置に固定する (ボス部屋など)
	};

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

	/// <summary>
	/// 追従モードにする (カメラ距離も通常に戻す)
	/// </summary>
	void SetFollowMode();

	/// <summary>
	/// 固定モードにする。以後 Update / SnapTo に何を渡しても target を見続ける
	/// </summary>
	/// <param name="target">注視点</param>
	/// <param name="radius">カメラの距離</param>
	void SetFixedMode(const Bonjin::Vector3& target, float radius);

	Mode GetMode() const { return mode_; }

	/// <summary>
	/// モードに合わせた注視点を返す (追従なら followTarget、固定なら固定位置)
	/// </summary>
	Bonjin::Vector3 ResolveDestination(const Bonjin::Vector3& followTarget) const;

	/// <summary>
	/// モードに合わせた注視点へ補間なしで合わせる
	/// </summary>
	void SnapTo(const Bonjin::Vector3& followTarget) { SetTargetInstant(ResolveDestination(followTarget)); }

	/// <summary>
	/// 幅 width × 高さ height (ワールド単位) の範囲がちょうど画面に収まるカメラ距離
	/// </summary>
	static float CalculateFitRadius(float width, float height);

	void SetLerpFactor(float factor) { lerpFactor_ = factor; }
	float GetLerpFactor() const { return lerpFactor_; }
	const Bonjin::Vector3& GetCurrentTarget() const { return currentTarget_; }
	Bonjin::Camera* GetCamera() const { return camera_; }

	/// <summary>
	/// カメラの距離（半径）を設定・取得・リセット
	/// リセットはモードの基本の距離に戻す (追従: 既定の距離 / 固定: SetFixedMode で渡した距離)
	/// </summary>
	void SetCameraRadius(float radius);
	float GetCameraRadius() const;
	void ResetCameraRadius();
	float GetBaseRadius() const { return baseRadius_; }

	/// <summary>
	/// ImGuiでの編集用描画
	/// </summary>
	void DrawImGui();

private:
	Bonjin::Camera* camera_ = nullptr;
	Bonjin::Vector3 currentTarget_ = { 0.0f, 0.0f, 0.0f };

	Mode mode_ = Mode::kFollow;
	Bonjin::Vector3 fixedTarget_ = { 0.0f, 0.0f, 0.0f };
	float baseRadius_ = Bonjin::Camera::kDefaultRadius; // ResetCameraRadius で戻す距離

	bool isLerpEnabled_ = true;
	float lerpFactor_ = 5.0f; // 追従速度係数 (大きいほど素早く追従)
};
