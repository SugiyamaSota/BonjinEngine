#include "SkyBoxConfig.h"

#include "rootSignatureBuilder/RootSignatureBuilder.h"
#include "../PipelineConfigHelper.h"

namespace Bonjin {

using namespace PipelineConfigHelper;

const wchar_t* SkyBoxConfig::GetShaderPath(ShaderStage stage) const {
	if (stage == ShaderStage::kVertex) {
		return L"resources/shader/skybox/SkyBox.VS.hlsl";
	} else {
		return L"resources/shader/skybox/SkyBox.PS.hlsl";
	}
}

Microsoft::WRL::ComPtr<ID3D12RootSignature> SkyBoxConfig::CreateRootSignature(ID3D12Device* device) {

	RootSignatureBuilder rootSigBuilder;
	rootSigBuilder.SetFlags(D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	const D3D12_DESCRIPTOR_RANGE descriptorRange[] = { MakeSrvRange(0, 2) }; // t0, t1

	rootSigBuilder.AddRootParameter(MakeCbvParam(0, D3D12_SHADER_VISIBILITY_PIXEL));            // 0: マテリアル
	rootSigBuilder.AddRootParameter(MakeCbvParam(0, D3D12_SHADER_VISIBILITY_VERTEX));           // 1: WVP
	rootSigBuilder.AddRootParameter(MakeTableParam(descriptorRange, D3D12_SHADER_VISIBILITY_PIXEL)); // 2: テクスチャ
	rootSigBuilder.AddRootParameter(MakeCbvParam(1, D3D12_SHADER_VISIBILITY_PIXEL));            // 3: ディレクショナルライト
	rootSigBuilder.AddRootParameter(MakeCbvParam(2, D3D12_SHADER_VISIBILITY_PIXEL));            // 4: カメラ
	rootSigBuilder.AddRootParameter(MakeCbvParam(3, D3D12_SHADER_VISIBILITY_PIXEL));            // 5: ポイントライト
	rootSigBuilder.AddRootParameter(MakeCbvParam(4, D3D12_SHADER_VISIBILITY_PIXEL));            // 6: スポットライト

	rootSigBuilder.AddStaticSampler(MakeStaticSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP));

	return  rootSigBuilder.Build(device);
}

std::vector<D3D12_INPUT_ELEMENT_DESC> SkyBoxConfig::GetInputElements() {

	return {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, D3D12_APPEND_ALIGNED_ELEMENT },
		{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT,    0, D3D12_APPEND_ALIGNED_ELEMENT }
	};
}

void SkyBoxConfig::CustomSetupPSO(
	GraphicsPipelineStateBuilder& psoBuilder,
	D3D12_FILL_MODE fillMode,
	D3D12_CULL_MODE cullMode)
{
	psoBuilder.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE);
	psoBuilder.SetDepthStencilState(MakeDepthDesc(true, false));
	psoBuilder.SetRasterizerState(MakeRasterizerDesc(fillMode, cullMode));
}

} // namespace Bonjin
