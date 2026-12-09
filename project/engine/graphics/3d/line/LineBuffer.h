#pragma once
#include <cstdint>
#include <d3d12.h>
#include <wrl/client.h>
#include "Struct.h"
#include "graphicsPipelineStateBuilder/GraphicsPipelineStateBuilder.h" // BlendMode

namespace Bonjin {

/// <summary>
/// ライン描画 (LINELIST) 用の頂点バッファと行列バッファをまとめたもの
/// Line2D / Line3D / Lightning3D / FrayLine3D / DebugCircle3D / SkeletonDebugRenderer で共通
/// </summary>
class LineBuffer {
public:
    struct Vertex {
        Vector4 position;
        Vector4 color;
    };

    LineBuffer() = default;
    ~LineBuffer();
    LineBuffer(const LineBuffer&) = delete;
    LineBuffer& operator=(const LineBuffer&) = delete;

    /// <summary>
    /// バッファを作ってMapする (行列は単位行列で初期化)
    /// </summary>
    /// <param name="maxVertexCount">確保する頂点数</param>
    void Initialize(uint32_t maxVertexCount);

    /// <summary>
    /// ラインを描画する
    /// </summary>
    /// <param name="vertexCount">描画する頂点数</param>
    /// <param name="blendMode">ブレンドモード</param>
    void Draw(uint32_t vertexCount, BlendMode blendMode = BlendMode::kNormal) const;

    // Map済みの書き込み先
    Vertex* GetVertexData() const { return vertexData_; }
    Matrix4x4* GetMatrixData() const { return matrixData_; }

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> matrixResource_;
    Vertex* vertexData_ = nullptr;
    Matrix4x4* matrixData_ = nullptr;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
};

}
