#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include <vector>
#include <random>
#include "GpuParticleStructs.h"

namespace Bonjin {
	class Camera;
	class DirectXCommon;

class GpuParticleManager {
public:
    static GpuParticleManager* GetInstance();

    void Initialize();
    void Finalize();

    void Update(float deltaTime, const Camera* camera);
    void Draw(const Camera* camera);

    void EmitLightning(const GpuLightningConfig& config);
    void EmitSparks(const Vector3& pos, int count, const Vector4& color, float speed = 5.0f, float lifeTime = 0.4f, float scale = 0.12f);
    void EmitRadialSparks(const Vector3& pos, int count, const Vector4& color, const Vector3& planeRight, const Vector3& planeUp, float speed = 8.0f, float lifeTime = 0.5f, float scale = 0.18f);
    void EmitFlashGlow(const Vector3& pos, const Vector4& color, float scale = 1.0f, float lifeTime = 0.3f, float intensity = 3.0f);
    // 広がりながら消える光沢のあるリング（ハイライトが輪に沿って回る）
    void EmitGlossRing(const Vector3& pos, const Vector4& color, float scale = 2.0f, float lifeTime = 0.5f, float intensity = 2.5f, float spin = 2.5f);
    void Clear();
    void DrawImGui();

private:
    GpuParticleManager() = default;
    ~GpuParticleManager() = default;
    GpuParticleManager(const GpuParticleManager&) = delete;
    GpuParticleManager& operator=(const GpuParticleManager&) = delete;

    void CreateBuffers();
    int AllocateParticle();
    void GenerateSubdividedLine(const Vector3& start, const Vector3& end, float maxOffset, int depth, std::vector<Vector3>& outPoints);

private:
    static constexpr uint32_t kMaxParticles = 16384;
    // 雷の分割数の上限 (2^10 = 1024節点)。長い雷で粒が足りなくなるのを防ぎつつ、使いすぎを抑える
    static constexpr int kMaxLightningSubdivisions = 10;
    static constexpr uint32_t kVertexCount = 4;
    static constexpr uint32_t kIndexCount = 6;

    DirectXCommon* dxCommon_ = nullptr;
    ID3D12Device* device_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
    D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

    Microsoft::WRL::ComPtr<ID3D12Resource> sceneResource_;
    GpuSceneBuffer* sceneData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> instancingResource_;
    ParticleDataGPU* mappedGpuData_ = nullptr;
    uint32_t srvIndex_ = 0;
    D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU_{};

    std::vector<ParticleState> particles_;
    uint32_t activeCount_ = 0;
    float globalTime_ = 0.0f;

    std::mt19937 randomEngine_;
    std::uniform_real_distribution<float> dist01_{ 0.0f, 1.0f };
    std::uniform_real_distribution<float> distSigned_{ -1.0f, 1.0f };

    GpuLightningConfig testConfig_{};
};

} // namespace Bonjin
