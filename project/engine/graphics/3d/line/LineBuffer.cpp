#include "LineBuffer.h"
#include "DirectXCommon.h"
#include "function/function.h"
#include "PSOManager.h"
#include "Matrix.h"

namespace Bonjin {

LineBuffer::~LineBuffer() {
    if (vertexResource_) {
        vertexResource_->Unmap(0, nullptr);
    }
    if (matrixResource_) {
        matrixResource_->Unmap(0, nullptr);
    }
}

void LineBuffer::Initialize(uint32_t maxVertexCount) {
    ID3D12Device* device = DirectXCommon::GetInstance()->GetDevice();

    // 頂点バッファ
    vertexResource_ = CreateBufferResource(device, sizeof(Vertex) * maxVertexCount);
    vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));

    vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
    vertexBufferView_.SizeInBytes = static_cast<UINT>(sizeof(Vertex) * maxVertexCount);
    vertexBufferView_.StrideInBytes = sizeof(Vertex);

    // 行列バッファ
    matrixResource_ = CreateBufferResource(device, sizeof(Matrix4x4));
    matrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&matrixData_));
    *matrixData_ = MakeIdentity4x4();
}

void LineBuffer::Draw(uint32_t vertexCount, BlendMode blendMode) const {
    DirectXCommon* dxCommon = DirectXCommon::GetInstance();
    ID3D12GraphicsCommandList* commandList = dxCommon->GetCommandList();
    PSOManager* psoManager = dxCommon->GetPSO();

    ID3D12PipelineState* pipelineState = psoManager->GetPipelineState(
        dxCommon->GetDevice(),
        PrimitiveType::kLine,
        blendMode,
        D3D12_FILL_MODE_SOLID,
        D3D12_CULL_MODE_NONE);

    commandList->SetGraphicsRootSignature(psoManager->GetRootSignature(PrimitiveType::kLine));
    commandList->SetPipelineState(pipelineState);
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_LINELIST);
    commandList->SetGraphicsRootConstantBufferView(0, matrixResource_->GetGPUVirtualAddress());
    commandList->DrawInstanced(vertexCount, 1, 0, 0);
}

}
