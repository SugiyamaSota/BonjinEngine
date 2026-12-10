#include "SkeletonDebugRenderer.h"

#include <algorithm>

#include "Camera.h"
#include "DirectXCommon.h"
#include "Matrix.h"
#include "PSOManager.h"
#include "function/function.h"

namespace Bonjin {

namespace {
Vector4 GetJointPosition(const Joint& joint) {
	return {
		joint.skeletonSpaceMatrix.m[3][0],
		joint.skeletonSpaceMatrix.m[3][1],
		joint.skeletonSpaceMatrix.m[3][2],
		1.0f
	};
}
}

void SkeletonDebugRenderer::Initialize(size_t maxJointCount) {
	maxVertexCount_ = std::max<size_t>(2, maxJointCount * 2);

	lineBuffer_.Initialize(static_cast<uint32_t>(maxVertexCount_));
	vertexData_ = lineBuffer_.GetVertexData();
	matrixData_ = lineBuffer_.GetMatrixData();
}

void SkeletonDebugRenderer::Update(
	const Skeleton& skeleton,
	const Matrix4x4& worldMatrix,
	const Camera* camera) {

	vertexCount_ = 0;
	for (const Joint& joint : skeleton.joints) {
		if (!joint.parent.has_value() || vertexCount_ + 2 > maxVertexCount_) {
			continue;
		}

		const Joint& parent = skeleton.joints[*joint.parent];
		vertexData_[vertexCount_++] = { GetJointPosition(parent), color_ };
		vertexData_[vertexCount_++] = { GetJointPosition(joint), color_ };
	}

	*matrixData_ = Multiply(worldMatrix, camera->GetViewProjectionMatrix());
}

void SkeletonDebugRenderer::Draw() {
	if (vertexCount_ == 0) {
		return;
	}

	lineBuffer_.Draw(vertexCount_, BlendMode::kNone);
}

} // namespace Bonjin
