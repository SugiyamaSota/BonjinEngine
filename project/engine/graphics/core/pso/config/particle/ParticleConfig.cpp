#include "ParticleConfig.h"

#include "rootSignatureBuilder/RootSignatureBuilder.h"
#include "../PipelineConfigHelper.h"

namespace Bonjin {

using namespace PipelineConfigHelper;

const wchar_t* ParticleConfigEx::GetShaderPath(ShaderStage stage) const {
	if (stage == ShaderStage::kVertex) {
		return L"resources/shader/particle/Particle.VS.hlsl";
	} else {
		return L"resources/shader/particle/Particle.PS.hlsl";
	}
}

Microsoft::WRL::ComPtr<ID3D12RootSignature> ParticleConfigEx::CreateRootSignature(ID3D12Device* device) {
	// パーティクル
	RootSignatureBuilder rootSigBuilder;
	rootSigBuilder.SetFlags(D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	const D3D12_DESCRIPTOR_RANGE instanceDescriptorRange[] = { MakeSrvRange(0) }; // VS の t0 (インスタンスデータ)
	const D3D12_DESCRIPTOR_RANGE textureDescriptorRange[] = { MakeSrvRange(1) };  // PS の テクスチャ

	rootSigBuilder.AddRootParameter(MakeCbvParam(0, D3D12_SHADER_VISIBILITY_ALL));                          // 0: マテリアル (VS/PS)
	rootSigBuilder.AddRootParameter(MakeTableParam(instanceDescriptorRange, D3D12_SHADER_VISIBILITY_VERTEX)); // 1: インスタンスデータ
	rootSigBuilder.AddRootParameter(MakeTableParam(textureDescriptorRange, D3D12_SHADER_VISIBILITY_PIXEL));   // 2: テクスチャ
	rootSigBuilder.AddRootParameter(MakeCbvParam(1, D3D12_SHADER_VISIBILITY_PIXEL));                        // 3: ライト (b1)

	// V だけ CLAMP (縦方向の端がにじまないように)
	rootSigBuilder.AddStaticSampler(MakeStaticSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR,
		D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_WRAP));

	return  rootSigBuilder.Build(device);
}

std::vector<D3D12_INPUT_ELEMENT_DESC> ParticleConfigEx::GetInputElements() {

	return {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, D3D12_APPEND_ALIGNED_ELEMENT },
		{ "COLOR",   0, DXGI_FORMAT_R32G32B32A32_FLOAT,    0, D3D12_APPEND_ALIGNED_ELEMENT }
	};
}

void ParticleConfigEx::CustomSetupPSO(
	GraphicsPipelineStateBuilder& psoBuilder,
	D3D12_FILL_MODE fillMode,
	D3D12_CULL_MODE /*cullMode*/)
{
	psoBuilder.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE);
	psoBuilder.SetDepthStencilState(MakeDepthDesc(true, true));
	psoBuilder.SetRasterizerState(MakeRasterizerDesc(fillMode, D3D12_CULL_MODE_NONE));
}

} // namespace Bonjin
