#include "SpriteConfig.h"

#include "rootSignatureBuilder/RootSignatureBuilder.h"
#include "../PipelineConfigHelper.h"

namespace Bonjin {

using namespace PipelineConfigHelper;

const wchar_t* SpriteConfig::GetShaderPath(ShaderStage stage) const {
	if (stage == ShaderStage::kVertex) {
		return L"resources/shader/sprite/Sprite.VS.hlsl";
	}
	return L"resources/shader/sprite/Sprite.PS.hlsl";
}

Microsoft::WRL::ComPtr<ID3D12RootSignature> SpriteConfig::CreateRootSignature(ID3D12Device* device) {
	RootSignatureBuilder rootSigBuilder;
	rootSigBuilder.SetFlags(D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	const D3D12_DESCRIPTOR_RANGE descriptorRangeT0[] = { MakeSrvRange(0) }; // テクスチャ

	rootSigBuilder.AddRootParameter(MakeCbvParam(0, D3D12_SHADER_VISIBILITY_PIXEL));             // 0: マテリアル
	rootSigBuilder.AddRootParameter(MakeCbvParam(0, D3D12_SHADER_VISIBILITY_VERTEX));            // 1: WVP
	rootSigBuilder.AddRootParameter(MakeTableParam(descriptorRangeT0, D3D12_SHADER_VISIBILITY_PIXEL)); // 2: テクスチャ

	rootSigBuilder.AddStaticSampler(MakeStaticSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_CLAMP));

	return rootSigBuilder.Build(device);
}

std::vector<D3D12_INPUT_ELEMENT_DESC> SpriteConfig::GetInputElements() {
	return {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, D3D12_APPEND_ALIGNED_ELEMENT },
		{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT,    0, D3D12_APPEND_ALIGNED_ELEMENT }
	};
}

void SpriteConfig::CustomSetupPSO(
	GraphicsPipelineStateBuilder& psoBuilder,
	D3D12_FILL_MODE fillMode,
	D3D12_CULL_MODE /*cullMode*/)
{
	psoBuilder.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE);
	psoBuilder.SetDepthStencilState(MakeDepthDesc(false, false));
	psoBuilder.SetRasterizerState(MakeRasterizerDesc(fillMode, D3D12_CULL_MODE_NONE));
}

} // namespace Bonjin
