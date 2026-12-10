#include "Camera.h"
#include"../bonjin/BonjinEngine.h"

namespace Bonjin {

const float PI = 3.1415926535f;

float DegToRad(float deg) {
	return deg * (PI / 180.0f);
}

void Camera::Initialize(uint32_t clientWidth, uint32_t clientHeight) {
	radius_ = kDefaultRadius;
	direction_ = Direction::kBack;

	if (direction_ == Direction::kFront) {
		theta_ = DegToRad(0.0f);
	} else {
		theta_ = DegToRad(180.0f);
	}
	phi_ = DegToRad(75.0f);
	targetPosition_ = { 0,0,0 };
	isTargeting_ = true;
	farZ_ = kDefaultFarZ;

	viewMatrix_ = MakeIdentity4x4();
	projectionMatrix_ = MakePerspectiveFovMatrix(kDefaultFovY, float(clientWidth) / float(clientHeight), kDefaultNearZ, farZ_);
}

void Camera::Update(CameraType type) {
#ifdef USE_IMGUI
	// デバッグ用: Rキーでカメラの位置と角度を初期状態に戻す (Debugビルドのみ)
	if (Input::GetInstance()->IsTrigger(DIK_R)) {
		ResetPosition();
		ResetRotation();
	}
#endif
	switch (type) {
	case CameraType::kNormal:
		break;
	case CameraType::kDebug:
		Move();
		Rotate();
		break;
	}

	CalculateCameraPositionAndRotation();

	shakeOffset_ = { 0.0f, 0.0f, 0.0f };
	if (shakeDuration_ > 0.0f) {
		// ランダムな方向に揺らす (RandomEngineなどは適宜プロジェクトのものを使用)
		// ここでは簡易的に -1.0 ~ 1.0 の範囲で計算
		shakeOffset_.x = ((float)rand() / RAND_MAX * 2.0f - 1.0f) * shakeIntensity_;
		shakeOffset_.y = ((float)rand() / RAND_MAX * 2.0f - 1.0f) * shakeIntensity_;

		// 時間を減衰させる (deltaTimeが引数にない場合は固定値 1/60等)
		shakeDuration_ -= Bonjin::Time::kFixedDeltaTime;
	}

	// --- 行列生成 ---
	Vector3 up = { 0, 1, 0 };
	// 本来の座標にシェイク分を足した「現在の表示位置」
	Vector3 currentEye = Add(translation_, shakeOffset_);

	viewMatrix_ = MakeLookAtMatrix(currentEye, targetPosition_, up);
	viewProjectionMatrix_ = Multiply(viewMatrix_, projectionMatrix_);
}

void Camera::Move() {
	Input* input = Input::GetInstance();

	// マウスホイールによるズーム
	if (input->GetMouseWheel() != 0) {
		long mouseDeltaZ = input->GetMouseWheel();

		// multiSpeed_ -> zoomSpeed_ に変更
		radius_ -= static_cast<float>(mouseDeltaZ) * zoomSpeed_;
		radius_ = std::clamp(radius_, 1.0f, 500.0f);
	}

	// マウスによる上下左右移動
	if (input->IsMousePress(2) && input->IsPress(DIK_LSHIFT)) {
		long mouseDeltaX = input->GetMouseDeltaX();
		long mouseDeltaY = input->GetMouseDeltaY();

		Vector3 moveLocal = {
			// multiSpeed_ -> moveSpeed_ に変更
			static_cast<float>(-mouseDeltaX) * moveSpeed_, // X軸方向 (左右)
			// multiSpeed_ -> moveSpeed_ に変更
			static_cast<float>(mouseDeltaY) * moveSpeed_,  // Y軸方向 (上下)
			0.0f
		};

		// ローカル移動ベクトルをワールド座標系に変換
		Matrix4x4 cameraWorldMatrix = Inverse(viewMatrix_);
		Vector3 worldRight = { cameraWorldMatrix.m[0][0], cameraWorldMatrix.m[0][1], cameraWorldMatrix.m[0][2] };
		Vector3 worldUp = { cameraWorldMatrix.m[1][0], cameraWorldMatrix.m[1][1], cameraWorldMatrix.m[1][2] };

		// worldRightとworldUpを使ってtargetPosition_を更新
		targetPosition_ = Add(targetPosition_, Multiply(moveLocal.x, worldRight));
		targetPosition_ = Add(targetPosition_, Multiply(moveLocal.y, worldUp));
	}
}

void Camera::Rotate() {
	Input* input = Input::GetInstance();

	// マウスによる回転処理
	if (input->IsMousePress(2) && !input->IsPress(DIK_LSHIFT)) {
		long mouseDeltaX = input->GetMouseDeltaX();
		long mouseDeltaY = input->GetMouseDeltaY();

		// Y軸回転 (multiSpeed_ -> rotateSpeed_ に変更)
		theta_ += static_cast<float>(mouseDeltaX) * rotateSpeed_;

		// X軸回転 (multiSpeed_ -> rotateSpeed_ に変更)
		phi_ += static_cast<float>(-mouseDeltaY) * rotateSpeed_;

		// 角度の最大最小
		const float MIN_PHI = DegToRad(1.0f);
		const float MAX_PHI = DegToRad(179.0f);
		phi_ = std::clamp(phi_, MIN_PHI, MAX_PHI);

	}
}
void Camera::CalculateCameraPositionAndRotation() {
	// XZ平面での投影された半径
	float projectedRadius = radius_ * std::sin(phi_);

	translation_.x = targetPosition_.x + radius_ * std::sin(phi_) * std::sin(theta_);
	translation_.y = targetPosition_.y + radius_ * std::cos(phi_);
	translation_.z = targetPosition_.z + radius_ * std::sin(phi_) * std::cos(theta_);

	matRot_ = Multiply(MakeRotateYMatrix(theta_), MakeRotateXMatrix(phi_));
}

void Camera::ResetPosition() {
	radius_ = kDefaultRadius;
	targetPosition_ = { 0,0,0 };
}

void Camera::ResetRotation() {
	theta_ = DegToRad(0.0f);
	phi_ = DegToRad(90.0f);
}

Matrix4x4 Camera::MakeLookAtMatrix(const Vector3& eye, const Vector3& target, const Vector3& up) {
	Vector3 zaxis = Normalize(Subtract(target, eye));
	//Vector3 xaxis = Normalize(Cross(zaxis, up));
	//Vector3 yaxis = Normalize(Cross(xaxis, zaxis));
	Vector3 xaxis = Normalize(Cross(up, zaxis));
	Vector3 yaxis = Normalize(Cross(zaxis, xaxis));

	Matrix4x4 result;
	result.m[0][0] = xaxis.x;
	result.m[0][1] = yaxis.x;
	result.m[0][2] = zaxis.x;
	result.m[0][3] = 0.0f;

	result.m[1][0] = xaxis.y;
	result.m[1][1] = yaxis.y;
	result.m[1][2] = zaxis.y;
	result.m[1][3] = 0.0f;

	result.m[2][0] = xaxis.z;
	result.m[2][1] = yaxis.z;
	result.m[2][2] = zaxis.z;
	result.m[2][3] = 0.0f;

	result.m[3][0] = -Dot(xaxis, eye);
	result.m[3][1] = -Dot(yaxis, eye);
	result.m[3][2] = -Dot(zaxis, eye);
	result.m[3][3] = 1.0f;

	return result;
}

void Camera::SetTarget(const Vector3& targetPosition) {
	targetPosition_ = targetPosition; isTargeting_ = true;
}

Vector3 Camera::Project(const Vector3& worldPos) {

	float clientWidth = float(WinApp::GetInstance()->GetClientWidth());
	float clientHeight = float(WinApp::GetInstance()->GetClientHeight());

	// 2. ビュープロジェクション行列を使って、ワールド座標をスクリーン空間のニア・ファー平面（-1.0 ～ 1.0）へ変換
	// 内部で w 除算が行われる既存の Conversion 関数を利用します
	Vector3 ndcPos = Conversion(worldPos, viewProjectionMatrix_);

	// 3. ビューポート変換を行ってスクリーン座標（ピクセル単位）へ変換
	// ビューポート行列と同じ計算を適用します
	Vector3 screenPos;
	screenPos.x = (ndcPos.x + 1.0f) * clientWidth * 0.5f;
	screenPos.y = (1.0f - ndcPos.y) * clientHeight * 0.5f; // Y軸は上下反転
	screenPos.z = ndcPos.z; // 深度値 (0.0 ～ 1.0)

	return screenPos;
}

Vector3 Camera::GetWorldPosition() const{
	return translation_;
}

} // namespace Bonjin
