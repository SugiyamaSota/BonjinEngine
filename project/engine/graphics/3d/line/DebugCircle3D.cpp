#include "DebugCircle3D.h"
#include "Camera.h"
#include "DirectXCommon.h"
#include "function/function.h"
#include "PSOManager.h"
#include "Matrix.h"
#include <cmath>

namespace Bonjin {

DebugCircle3D::DebugCircle3D() {
}

DebugCircle3D::~DebugCircle3D() {
    // バッファの解放は lineBuffer_ が行う
}

void DebugCircle3D::Initialize() {
    // kVertexCount 個の頂点リソースを確保
    lineBuffer_.Initialize(kVertexCount);
    vertexData_ = lineBuffer_.GetVertexData();
    matrixData_ = lineBuffer_.GetMatrixData();
}

void DebugCircle3D::Update(const Vector3& center, float radius, const Camera* camera, const Vector4& color) {
    color_ = color;

    // XY平面上の円を形成する頂点データを書き込む
    float angleStep = (2.0f * 3.14159265359f) / kSubdivisions;
    int vertexIndex = 0;
    
    // Z座標を少し手前にする (-0.1f)
    float zOffset = -0.1f;

    for (int i = 0; i < kSubdivisions; ++i) {
        float angle1 = i * angleStep;
        float angle2 = (i + 1) * angleStep;

        Vector3 p1 = {
            center.x + std::cos(angle1) * radius,
            center.y + std::sin(angle1) * radius,
            center.z + zOffset
        };
        Vector3 p2 = {
            center.x + std::cos(angle2) * radius,
            center.y + std::sin(angle2) * radius,
            center.z + zOffset
        };

        // 線のスタートとエンド
        vertexData_[vertexIndex++] = { {p1.x, p1.y, p1.z, 1.0f}, color_ };
        vertexData_[vertexIndex++] = { {p2.x, p2.y, p2.z, 1.0f}, color_ };
    }

    // WVP行列書き込み (ViewProjection)
    *matrixData_ = camera->GetViewProjectionMatrix();
}

void DebugCircle3D::Draw() {
    lineBuffer_.Draw(kVertexCount);
}

}
