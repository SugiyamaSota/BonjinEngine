#pragma once
#include <d3d12.h>

namespace Bonjin {

/// <summary>
/// PSO Config で毎回書いていたルートシグネチャ・PSO設定の部品を作るヘルパー
/// </summary>
namespace PipelineConfigHelper {

/// <summary>
/// SRV のディスクリプタレンジ (t{baseRegister} から numDescriptors 個)
/// ※ テーブルが指すので、Build() が終わるまで生きている変数に入れること
/// </summary>
inline D3D12_DESCRIPTOR_RANGE MakeSrvRange(UINT baseRegister, UINT numDescriptors = 1) {
	D3D12_DESCRIPTOR_RANGE range{};
	range.BaseShaderRegister = baseRegister;
	range.NumDescriptors = numDescriptors;
	range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	range.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
	return range;
}

/// <summary>
/// CBV のルートパラメータ (b{shaderRegister})
/// </summary>
inline D3D12_ROOT_PARAMETER MakeCbvParam(UINT shaderRegister, D3D12_SHADER_VISIBILITY visibility) {
	D3D12_ROOT_PARAMETER param{};
	param.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	param.ShaderVisibility = visibility;
	param.Descriptor.ShaderRegister = shaderRegister;
	return param;
}

/// <summary>
/// ディスクリプタテーブルのルートパラメータ
/// </summary>
template <UINT N>
inline D3D12_ROOT_PARAMETER MakeTableParam(const D3D12_DESCRIPTOR_RANGE (&ranges)[N], D3D12_SHADER_VISIBILITY visibility) {
	D3D12_ROOT_PARAMETER param{};
	param.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	param.ShaderVisibility = visibility;
	param.DescriptorTable.pDescriptorRanges = ranges;
	param.DescriptorTable.NumDescriptorRanges = N;
	return param;
}

/// <summary>
/// 静的サンプラー (U/V/W を個別に指定)
/// </summary>
inline D3D12_STATIC_SAMPLER_DESC MakeStaticSampler(
	UINT shaderRegister,
	D3D12_FILTER filter,
	D3D12_TEXTURE_ADDRESS_MODE addressU,
	D3D12_TEXTURE_ADDRESS_MODE addressV,
	D3D12_TEXTURE_ADDRESS_MODE addressW,
	D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_PIXEL) {
	D3D12_STATIC_SAMPLER_DESC sampler{};
	sampler.Filter = filter;
	sampler.AddressU = addressU;
	sampler.AddressV = addressV;
	sampler.AddressW = addressW;
	sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
	sampler.MaxLOD = D3D12_FLOAT32_MAX;
	sampler.ShaderRegister = shaderRegister;
	sampler.ShaderVisibility = visibility;
	return sampler;
}

/// <summary>
/// 静的サンプラー (U/V/W が同じ)
/// </summary>
inline D3D12_STATIC_SAMPLER_DESC MakeStaticSampler(
	UINT shaderRegister,
	D3D12_FILTER filter,
	D3D12_TEXTURE_ADDRESS_MODE addressMode,
	D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_PIXEL) {
	return MakeStaticSampler(shaderRegister, filter, addressMode, addressMode, addressMode, visibility);
}

/// <summary>
/// デプスステンシル設定
/// </summary>
/// <param name="enableDepth">深度テストをするか</param>
/// <param name="writeDepth">深度を書き込むか</param>
inline D3D12_DEPTH_STENCIL_DESC MakeDepthDesc(bool enableDepth, bool writeDepth) {
	D3D12_DEPTH_STENCIL_DESC depthDesc{};
	depthDesc.DepthEnable = enableDepth ? TRUE : FALSE;
	depthDesc.DepthWriteMask = writeDepth ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
	if (enableDepth) {
		depthDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
	}
	return depthDesc;
}

/// <summary>
/// ラスタライザー設定
/// </summary>
inline D3D12_RASTERIZER_DESC MakeRasterizerDesc(D3D12_FILL_MODE fillMode, D3D12_CULL_MODE cullMode) {
	D3D12_RASTERIZER_DESC rasterizerDesc{};
	rasterizerDesc.FillMode = fillMode;
	rasterizerDesc.CullMode = cullMode;
	return rasterizerDesc;
}

}

} // namespace Bonjin
