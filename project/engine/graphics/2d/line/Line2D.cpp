#include "Line2D.h"
#include "DirectXCommon.h"
#include "function/function.h"
#include "PSOManager.h"
#include "Convert.h"
#include "Matrix.h"
#include "windows/WinApp.h"

namespace Bonjin {

Line2D::Line2D() {
    // 既存のスプライトに合わせ、画面サイズの正射影行列を作成
    projectionMatrix_ = MakeOrthographicMatrix(0.0f, 0.0f, float(WinApp::kClientWidth), float(WinApp::kClientHeight), 0.0f, 100.0f);
}

Line2D::~Line2D() {
    // バッファの解放は lineBuffer_ が行う
}

void Line2D::Initialize() {
    // 2頂点分のリソースを確保
    lineBuffer_.Initialize(2);
    vertexData_ = lineBuffer_.GetVertexData();
    matrixData_ = lineBuffer_.GetMatrixData();
    *matrixData_ = projectionMatrix_;
}

void Line2D::Update(const Vector2& start, const Vector2& end, const Vector4& color) {
    color_ = color;

    // 頂点データ書き込み
    vertexData_[0] = { {start.x, start.y, 0.0f, 1.0f}, color_ };
    vertexData_[1] = { {end.x, end.y, 0.0f, 1.0f}, color_ };

    // WVP行列書き込み (Line2Dは2D描画のため、WorldもViewも単位行列、WVP = Projection)
    *matrixData_ = projectionMatrix_;
}

void Line2D::Draw() {
    lineBuffer_.Draw(2);
}

}
