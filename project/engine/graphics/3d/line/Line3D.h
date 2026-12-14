#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include "Struct.h"
#include "LineBuffer.h"

namespace Bonjin {
	class Camera;
	class DirectXCommon;

class Line3D {
public:
    Line3D();
    ~Line3D();

    void Initialize();
    void Update(const Vector3& start, const Vector3& end, const Camera* camera, const Vector4& color = { 1.0f, 1.0f, 1.0f, 1.0f });
    void Draw();

    void SetColor(const Vector4& color) { color_ = color; }

private:
    using LineVertex = LineBuffer::Vertex;

    LineBuffer lineBuffer_; // 頂点・行列バッファと描画
    
    LineVertex* vertexData_ = nullptr;
    Matrix4x4* matrixData_ = nullptr;

    Vector4 color_{ 1.0f, 1.0f, 1.0f, 1.0f };
};

}
