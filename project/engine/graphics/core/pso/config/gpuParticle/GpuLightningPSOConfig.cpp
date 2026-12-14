#include "GpuLightningPSOConfig.h"
#include "rootSignatureBuilder/RootSignatureBuilder.h"
#include "../PipelineConfigHelper.h"

namespace Bonjin {

using namespace PipelineConfigHelper;

const wchar_t* GpuLightningPSOConfig::GetShaderPath(ShaderStage stage) const {
    if (stage == ShaderStage::kVertex) {
        return L"resources/shader/gpuParticle/GpuLightning.VS.hlsl";
    } else {
        return L"resources/shader/gpuParticle/GpuLightning.PS.hlsl";
    }
}

Microsoft::WRL::ComPtr<ID3D12RootSignature> GpuLightningPSOConfig::CreateRootSignature(ID3D12Device* device) {
    RootSignatureBuilder rootSigBuilder;
    rootSigBuilder.SetFlags(D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

    // Root Parameter 0: Scene ConstantBuffer (b0) (ViewProjection, BillboardMatrix, CameraPos, Time)
    rootSigBuilder.AddRootParameter(MakeCbvParam(0, D3D12_SHADER_VISIBILITY_ALL));

    // Root Parameter 1: StructuredBuffer SRV Table (t0) (ParticleDataGPU)
    const D3D12_DESCRIPTOR_RANGE srvRange[] = { MakeSrvRange(0) };
    rootSigBuilder.AddRootParameter(MakeTableParam(srvRange, D3D12_SHADER_VISIBILITY_ALL));

    // Static Sampler
    rootSigBuilder.AddStaticSampler(MakeStaticSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_CLAMP));

    return rootSigBuilder.Build(device);
}

std::vector<D3D12_INPUT_ELEMENT_DESC> GpuLightningPSOConfig::GetInputElements() {
    return {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, D3D12_APPEND_ALIGNED_ELEMENT },
        { "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT }
    };
}

void GpuLightningPSOConfig::CustomSetupPSO(
    GraphicsPipelineStateBuilder& psoBuilder,
    D3D12_FILL_MODE fillMode,
    D3D12_CULL_MODE /*cullMode*/)
{
    psoBuilder.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE);
    psoBuilder.SetDepthStencilState(MakeDepthDesc(true, false)); // 深度テストはするが書き込まない
    psoBuilder.SetRasterizerState(MakeRasterizerDesc(fillMode, D3D12_CULL_MODE_NONE));
}

} // namespace Bonjin
