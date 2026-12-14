#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include "Struct.h"
#include "LineBuffer.h"

namespace Bonjin {
	class Camera;
	class DirectXCommon;

class Lightning3D {
public:
    Lightning3D();
    ~Lightning3D();

    void Initialize();
    void Update(const Vector3& start, const Vector3& end, const Camera* camera, const Vector4& color = { 0.3f, 0.6f, 1.0f, 1.0f }, float offsetRatio = 0.08f, float minOffset = 0.2f, float maxOffsetLimit = 1.5f);
    void Draw();

private:
    using LineVertex = LineBuffer::Vertex;

    static constexpr int kNumLines = 3;       // 稲妻の数
    static constexpr int kSubdivisions = 6;   // 1本の分割数
    static constexpr int kVertexCount = kNumLines * kSubdivisions * 2;

    LineBuffer lineBuffer_; // 頂点・行列バッファと描画
    
    LineVertex* vertexData_ = nullptr;
    Matrix4x4* matrixData_ = nullptr;

    Vector4 color_{ 0.3f, 0.6f, 1.0f, 1.0f };
};

}
