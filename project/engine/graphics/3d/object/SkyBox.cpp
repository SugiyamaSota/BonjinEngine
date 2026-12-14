#include "SkyBox.h"
#include "ModelManager.h"
#include "Camera.h"
#include "windows/WinApp.h"

namespace Bonjin {

SkyBox::SkyBox() : BaseObject() {
    primitiveType_ = PrimitiveType::kSkyBox;
    cullMode_ = CullMode::kNone;

    viewMatrix_ = MakeIdentity4x4();
    projectionMatrix_ = MakePerspectiveFovMatrix(Camera::kDefaultFovY, float(WinApp::kClientWidth) / float(WinApp::kClientHeight), Camera::kDefaultNearZ, Camera::kDefaultFarZ);
    viewProjectionMatrix_ = MakeIdentity4x4();
}

SkyBox::~SkyBox() {
    if (wvpResource_) wvpResource_->Unmap(0, nullptr);

    wvpResource_.Reset();

    wvpData_ = nullptr;
}

void SkyBox::SetupResources() {
    wvpResource_ = CreateBufferResource(device_, sizeof(TransformationMatrix));
    wvpResource_->Map(0, nullptr, reinterpret_cast<void**>(&wvpData_));
    wvpData_->WVP = MakeIdentity4x4();
    wvpData_->World = MakeIdentity4x4();
    wvpData_->WorldInverseTranspose = MakeIdentity4x4();
}

void SkyBox::Update(const WorldTransform& worldTransform, Camera* camera) {

  Matrix4x4 viewMatrix = camera->GetViewMatrix();
    // ビュー行列の移動成分（4行目の[3][0], [3][1], [3][2]）を 0 に強制上書きしてリセットする
    viewMatrix.m[3][0] = 0.0f;
    viewMatrix.m[3][1] = 0.0f;
    viewMatrix.m[3][2] = 0.0f;

    // スカイボックス自体の大きさを決めるワールド行列（巨大な箱にするために大きなスケールをかける）
    Matrix4x4 worldMatrix = MakeScaleMatrix(Vector3(500.0f, 500.0f, 500.0f)); 

    // 通常通りの合成
    Matrix4x4 worldViewMatrix = Multiply(worldMatrix, viewMatrix);
    Matrix4x4 wvpMatrix = Multiply(worldViewMatrix, camera->GetProjectionMatrix());

    // データを転送
    wvpData_->World = worldMatrix;
    wvpData_->WVP = wvpMatrix;
    wvpData_->WorldInverseTranspose = Inverse(Transpose(worldMatrix));

}

void SkyBox::Draw() {
    auto commandList = common_->GetCommandList();

    ID3D12PipelineState* pso = common_->GetPSO()->GetPipelineState(
        device_, primitiveType_, blendMode_, ToD3D12(fillMode_), ToD3D12(cullMode_)
    );

    commandList->SetGraphicsRootSignature(common_->GetPSO()->GetRootSignature(primitiveType_));
    commandList->SetPipelineState(pso);

    // SkyBox 特有のバインド
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(1, wvpResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetGPUHandle(textureHandle_));
    commandList->SetGraphicsRootConstantBufferView(3, LightManager::GetInstance()->GetDirectionalLightResource()->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(5, LightManager::GetInstance()->GetPointLightResource()->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(6, LightManager::GetInstance()->GetSpotLightResource()->GetGPUVirtualAddress());

    if (!modelData_.indices.empty()) {
        commandList->IASetIndexBuffer(&indexBufferView_);
        commandList->DrawIndexedInstanced(static_cast<UINT>(modelData_.indices.size()), 1, 0, 0, 0);
    } else {
        commandList->DrawInstanced(static_cast<UINT>(modelData_.vertices.size()), 1, 0, 0);
    }
}

void SkyBox::DrawImGui(const std::string& label) {
#ifdef USE_IMGUI
    if (!materialData_) return;

    if (ImGui::TreeNode(label.c_str())) {
        DrawBaseMaterialImGui();             // 共通項目
        DrawSpecularImGui("SkyBox Specular"); // SkyBox 特有の拡張項目
        ImGui::TreePop();
    }
#endif
}

} // namespace Bonjin
