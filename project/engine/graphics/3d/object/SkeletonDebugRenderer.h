#pragma once

#include <cstddef>
#include <d3d12.h>
#include <wrl/client.h>

#include "Skeleton.h"
#include "LineBuffer.h"

namespace Bonjin {

class Camera;

class SkeletonDebugRenderer {
public:
	SkeletonDebugRenderer() = default;
	~SkeletonDebugRenderer() = default;

	void Initialize(size_t maxJointCount);
	void Update(
		const Skeleton& skeleton,
		const Matrix4x4& worldMatrix,
		const Camera* camera);
	void Draw();

	void SetColor(const Vector4& color) { color_ = color; }

private:
	using LineVertex = Bonjin::LineBuffer::Vertex;

	Bonjin::LineBuffer lineBuffer_; // 頂点・行列バッファと描画
	LineVertex* vertexData_ = nullptr;
	Matrix4x4* matrixData_ = nullptr;
	size_t maxVertexCount_ = 0;
	uint32_t vertexCount_ = 0;
	Vector4 color_{ 0.1f, 1.0f, 0.2f, 1.0f };
};

} // namespace Bonjin
