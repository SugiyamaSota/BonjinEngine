#include "Line3D.h"
#include "Camera.h"
#include "DirectXCommon.h"
#include "function/function.h"
#include "PSOManager.h"
#include "Matrix.h"

namespace Bonjin {

Line3D::Line3D() {
}

Line3D::~Line3D() {
    // バッファの解放は lineBuffer_ が行う
}

void Line3D::Initialize() {
    // 2頂点分のリソースを確保
    lineBuffer_.Initialize(2);
    vertexData_ = lineBuffer_.GetVertexData();
    matrixData_ = lineBuffer_.GetMatrixData();
}

void Line3D::Update(const Vector3& start, const Vector3& end, const Camera* camera, const Vector4& color) {
    color_ = color;

    // 頂点データ書き込み
    vertexData_[0] = { {start.x, start.y, start.z, 1.0f}, color_ };
    vertexData_[1] = { {end.x, end.y, end.z, 1.0f}, color_ };

    // WVP行列書き込み (Line3Dはワールド座標系で描画するため、Worldは単位行列。よって WVP = ViewProjection)
    *matrixData_ = camera->GetViewProjectionMatrix();
}

void Line3D::Draw() {
    lineBuffer_.Draw(2);
}

}
