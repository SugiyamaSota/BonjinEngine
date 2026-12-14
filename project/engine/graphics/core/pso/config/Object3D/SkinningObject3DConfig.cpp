#include "SkinningObject3DConfig.h"

#include "rootSignatureBuilder/RootSignatureBuilder.h"
#include "../PipelineConfigHelper.h"

namespace Bonjin {

using namespace PipelineConfigHelper;

const wchar_t* SkinningObject3DConfig::GetShaderPath(ShaderStage stage) const {
	if (stage == ShaderStage::kVertex) {
		return L"resources/shader/object3d/SkinningObject3d.VS.hlsl";
	} else {
		return L"resources/shader/object3d/Object3d.PS.hlsl";
	}
}

Microsoft::WRL::ComPtr<ID3D12RootSignature> SkinningObject3DConfig::CreateRootSignature(ID3D12Device* device) {
	RootSignatureBuilder rootSigBuilder;
	rootSigBuilder.SetFlags(D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	const D3D12_DESCRIPTOR_RANGE descriptorRangeT0[] = { MakeSrvRange(0) }; // テクスチャ
	const D3D12_DESCRIPTOR_RANGE descriptorRangeT1[] = { MakeSrvRange(1) }; // 環境マップ
	const D3D12_DESCRIPTOR_RANGE descriptorRangeT2[] = { MakeSrvRange(0) }; // MatrixPalette (VS の t0)

	rootSigBuilder.AddRootParameter(MakeCbvParam(0, D3D12_SHADER_VISIBILITY_PIXEL));             // 0: マテリアル
	rootSigBuilder.AddRootParameter(MakeCbvParam(0, D3D12_SHADER_VISIBILITY_VERTEX));            // 1: WVP
	rootSigBuilder.AddRootParameter(MakeTableParam(descriptorRangeT0, D3D12_SHADER_VISIBILITY_PIXEL)); // 2: テクスチャ
	rootSigBuilder.AddRootParameter(MakeCbvParam(1, D3D12_SHADER_VISIBILITY_PIXEL));             // 3: ディレクショナルライト
	rootSigBuilder.AddRootParameter(MakeCbvParam(2, D3D12_SHADER_VISIBILITY_PIXEL));             // 4: カメラ
	rootSigBuilder.AddRootParameter(MakeCbvParam(3, D3D12_SHADER_VISIBILITY_PIXEL));             // 5: ポイントライト
	rootSigBuilder.AddRootParameter(MakeCbvParam(4, D3D12_SHADER_VISIBILITY_PIXEL));             // 6: スポットライト
	rootSigBuilder.AddRootParameter(MakeTableParam(descriptorRangeT1, D3D12_SHADER_VISIBILITY_PIXEL)); // 7: 環境マップ
	rootSigBuilder.AddRootParameter(MakeTableParam(descriptorRangeT2, D3D12_SHADER_VISIBILITY_VERTEX)); // 8: MatrixPalette

	rootSigBuilder.AddStaticSampler(MakeStaticSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP));

	return  rootSigBuilder.Build(device);
}

std::vector<D3D12_INPUT_ELEMENT_DESC> SkinningObject3DConfig::GetInputElements() {
	return {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, D3D12_APPEND_ALIGNED_ELEMENT },
		{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT,    0, D3D12_APPEND_ALIGNED_ELEMENT },
		{ "WEIGHT",   0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D12_APPEND_ALIGNED_ELEMENT }, // Slot 1
		{ "INDEX",    0, DXGI_FORMAT_R32G32B32A32_SINT,  1, D3D12_APPEND_ALIGNED_ELEMENT }  // Slot 1
	};
}

void SkinningObject3DConfig::CustomSetupPSO(
	GraphicsPipelineStateBuilder& psoBuilder,
	D3D12_FILL_MODE fillMode,
	D3D12_CULL_MODE cullMode)
{
	psoBuilder.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE);
	psoBuilder.SetDepthStencilState(MakeDepthDesc(true, true));
	psoBuilder.SetRasterizerState(MakeRasterizerDesc(fillMode, cullMode));
}

} // namespace Bonjin
