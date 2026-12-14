#include "CopyImageConfig.h"

#include "rootSignatureBuilder/RootSignatureBuilder.h"
#include "../PipelineConfigHelper.h"

namespace Bonjin {

using namespace PipelineConfigHelper;

CopyImageConfig::CopyImageConfig(const wchar_t* psPath) : psPath_(psPath) {}

const wchar_t* CopyImageConfig::GetShaderPath(ShaderStage stage) const {
	if (stage == ShaderStage::kVertex) {
		return L"resources/shader/postEffect/FullScreen.VS.hlsl";
	} else {
		return psPath_;
	}
}

Microsoft::WRL::ComPtr<ID3D12RootSignature> CopyImageConfig::CreateRootSignature(ID3D12Device* device) {
	// コピーイメージRootSignatureBuilder
	RootSignatureBuilder rootSigBuilder;
	rootSigBuilder.SetFlags(D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	const D3D12_DESCRIPTOR_RANGE descriptorRangeT0[] = { MakeSrvRange(0) }; // t0: Color texture
	const D3D12_DESCRIPTOR_RANGE descriptorRangeT1[] = { MakeSrvRange(1) }; // t1: Depth texture

	rootSigBuilder.AddRootParameter(MakeTableParam(descriptorRangeT0, D3D12_SHADER_VISIBILITY_PIXEL)); // 0: t0
	rootSigBuilder.AddRootParameter(MakeTableParam(descriptorRangeT1, D3D12_SHADER_VISIBILITY_PIXEL)); // 1: t1
	rootSigBuilder.AddRootParameter(MakeCbvParam(0, D3D12_SHADER_VISIBILITY_PIXEL));                   // 2: b0 (Material)

	// サンプラーの設定 (s0: LINEAR, s1: POINT)
	rootSigBuilder.AddStaticSampler(MakeStaticSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_CLAMP));
	rootSigBuilder.AddStaticSampler(MakeStaticSampler(1, D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_CLAMP));

	return  rootSigBuilder.Build(device);
}

std::vector<D3D12_INPUT_ELEMENT_DESC> CopyImageConfig::GetInputElements() {
	return {};
}

void CopyImageConfig::CustomSetupPSO(
	GraphicsPipelineStateBuilder& psoBuilder,
	D3D12_FILL_MODE fillMode,
	D3D12_CULL_MODE /*cullMode*/)
{
	// 全画面パス（CopyImage）用のトポロジー設定
	psoBuilder.SetPrimitiveTopologyType(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE);

	// ⭐ 深度テスト・深度書き込みを完全に無効化する
	psoBuilder.SetDepthStencilState(MakeDepthDesc(false, false));

	// ⭐ 全画面描画のため、カリングを完全に無効化 (引数のcullModeを無視してNONEにする)
	psoBuilder.SetRasterizerState(MakeRasterizerDesc(fillMode, D3D12_CULL_MODE_NONE));
}

} // namespace Bonjin
