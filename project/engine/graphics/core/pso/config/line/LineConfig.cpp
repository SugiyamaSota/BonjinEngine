#include "LineConfig.h"

#include "rootSignatureBuilder/RootSignatureBuilder.h"
#include "../PipelineConfigHelper.h"

namespace Bonjin {

using namespace PipelineConfigHelper;

const wchar_t* LineConfig::GetShaderPath(ShaderStage stage) const {
	if (stage == ShaderStage::kVertex) {
		return L"resources/shader/line/Line.VS.hlsl";
	}
	return L"resources/shader/line/Line.PS.hlsl";
}

Microsoft::WRL::ComPtr<ID3D12RootSignature> LineConfig::CreateRootSignature(ID3D12Device* device) {
	RootSignatureBuilder builder;
	builder.SetFlags(D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	builder.AddRootParameter(MakeCbvParam(0, D3D12_SHADER_VISIBILITY_VERTEX)); // 変換行列

	return builder.Build(device);
}

std::vector<D3D12_INPUT_ELEMENT_DESC> LineConfig::GetInputElements() {
	return {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT },
		{ "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT },
	};
}

void LineConfig::CustomSetupPSO(
	GraphicsPipelineStateBuilder& psoBuilder,
	D3D12_FILL_MODE,
	D3D12_CULL_MODE) {

	psoBuilder.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE);
	psoBuilder.SetDepthStencilState(MakeDepthDesc(true, false));

	D3D12_RASTERIZER_DESC rasterizerDesc = MakeRasterizerDesc(D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE);
	rasterizerDesc.DepthClipEnable = true;
	psoBuilder.SetRasterizerState(rasterizerDesc);
}

} // namespace Bonjin
