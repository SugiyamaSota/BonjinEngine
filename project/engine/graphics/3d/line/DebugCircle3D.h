#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include "Struct.h"
#include "LineBuffer.h"

namespace Bonjin {
	class Camera;
	class DirectXCommon;

class DebugCircle3D {
public:
    DebugCircle3D();
    ~DebugCircle3D();

    void Initialize();
    void Update(const Vector3& center, float radius, const Camera* camera, const Vector4& color = { 1.0f, 1.0f, 1.0f, 1.0f });
    void Draw();

private:
    using LineVertex = LineBuffer::Vertex;

    static inline const int kSubdivisions = 32;
    static inline const int kVertexCount = kSubdivisions * 2;

    LineBuffer lineBuffer_; // 頂点・行列バッファと描画
    
    LineVertex* vertexData_ = nullptr;
    Matrix4x4* matrixData_ = nullptr;

    Vector4 color_{ 1.0f, 1.0f, 1.0f, 1.0f };
};

}
