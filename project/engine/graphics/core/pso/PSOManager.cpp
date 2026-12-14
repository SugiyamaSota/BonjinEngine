#include "PSOManager.h"
#include <cassert>

// 各形状のconfigクラスのインクルード
#include "config/Object3D/Object3DConfig.h"
#include "config/Object3D/SkinningObject3DConfig.h"
#include "config/particle/ParticleConfig.h"
#include "config/sprite/SpriteConfig.h"
#include "config/skyBox/SkyBoxConfig.h"
#include "config/copyImage/CopyImageConfig.h"
#include "config/line/LineConfig.h"
#include "GpuLightningPSOConfig.h"

namespace Bonjin {

PSOManager::PSOManager() {
	// dxcの初期化
	shaderCompiler_.InitializeDxc();

	// pso生成時にconfigを取得
	configs_[static_cast<size_t>(PrimitiveType::kObject3D)] = std::make_unique<Object3DConfig>();   // object3D
	configs_[static_cast<size_t>(PrimitiveType::kSprite)] = std::make_unique<SpriteConfig>();       // sprite
	configs_[static_cast<size_t>(PrimitiveType::kParticle)] = std::make_unique<ParticleConfigEx>(); // particle
	configs_[static_cast<size_t>(PrimitiveType::kSkyBox)] = std::make_unique<SkyBoxConfig>();       // skyBox
	configs_[static_cast<size_t>(PrimitiveType::kLine)] = std::make_unique<LineConfig>();            // debug line
	configs_[static_cast<size_t>(PrimitiveType::kGpuLightning)] = std::make_unique<GpuLightningPSOConfig>(); // GPU Lightning

	// 各種ポストエフェクトのConfig
	configs_[static_cast<size_t>(PrimitiveType::kPostEffectFullScreen)] = std::make_unique<CopyImageConfig>(L"resources/shader/postEffect/FullScreen.PS.hlsl");
	configs_[static_cast<size_t>(PrimitiveType::kPostEffectBoxFilter)] = std::make_unique<CopyImageConfig>(L"resources/shader/postEffect/BoxFilter.PS.hlsl");
	configs_[static_cast<size_t>(PrimitiveType::kPostEffectGaussianFilter)] = std::make_unique<CopyImageConfig>(L"resources/shader/postEffect/GaussianFilter.PS.hlsl");
	configs_[static_cast<size_t>(PrimitiveType::kPostEffectLuminanceOutline)] = std::make_unique<CopyImageConfig>(L"resources/shader/postEffect/LuminanceBasedOutline.PS.hlsl");
	configs_[static_cast<size_t>(PrimitiveType::kPostEffectDepthOutline)] = std::make_unique<CopyImageConfig>(L"resources/shader/postEffect/DepthBasedOutline.PS.hlsl");
	configs_[static_cast<size_t>(PrimitiveType::kPostEffectRadialBlur)] = std::make_unique<CopyImageConfig>(L"resources/shader/postEffect/RadialBlur.PS.hlsl");
	configs_[static_cast<size_t>(PrimitiveType::kPostEffectDissolve)] = std::make_unique<CopyImageConfig>(L"resources/shader/postEffect/Dissolve.PS.hlsl");
	configs_[static_cast<size_t>(PrimitiveType::kPostEffectRandomNoise)] = std::make_unique<CopyImageConfig>(L"resources/shader/postEffect/RandomNoise.PS.hlsl");
	configs_[static_cast<size_t>(PrimitiveType::kSkinningObject3D)] = std::make_unique<SkinningObject3DConfig>();
	configs_[static_cast<size_t>(PrimitiveType::kPostEffectHSVFilter)] = std::make_unique<CopyImageConfig>(L"resources/shader/postEffect/HSVFilter.PS.hlsl");
	configs_[static_cast<size_t>(PrimitiveType::kPostEffectCRTShutDown)] = std::make_unique<CopyImageConfig>(L"resources/shader/postEffect/CRTShutDown.PS.hlsl");
	configs_[static_cast<size_t>(PrimitiveType::kPostEffectDigitalDissolve)] = std::make_unique<CopyImageConfig>(L"resources/shader/postEffect/DigitalDissolve.PS.hlsl");
	configs_[static_cast<size_t>(PrimitiveType::kPostEffectSimpleFade)] = std::make_unique<CopyImageConfig>(L"resources/shader/postEffect/SimpleFade.PS.hlsl");

}

PSOManager::~PSOManager() {}

void PSOManager::Initialize(ID3D12Device* device, DXGI_FORMAT rtvFormat, DXGI_FORMAT dsvFormat)
{
	
	/// --- 形状ごとのRoorSignature ---
	CreateRootSignature(device);

	/// --- 共通の初期化 ---
	// RasterizerState
	rasterizerDesc_.CullMode = D3D12_CULL_MODE_BACK;
	rasterizerDesc_.FillMode = D3D12_FILL_MODE_SOLID;

	/// --- シェーダー ---
	CompileAllShaders();

	/// --- InputLayout ---
	CreateInputLayout();

	/// --- Format ---
	rtvFormat_ = rtvFormat;
	dsvFormat_ = dsvFormat;

	/// --- PSOの事前ウォームアップ ---
	WarmUpPSOs(device);
}

void PSOManager::CreateRootSignature(ID3D12Device* device)
{

	for (size_t idx = 0; idx < static_cast<size_t>(PrimitiveType::kCount); ++idx) {
		if (configs_[idx]) {
			rootSignatures_[idx] = configs_[idx]->CreateRootSignature(device);
		}
	}

}

void PSOManager::CompileAllShaders() {
	for (int i = 0; i < static_cast<int>(PrimitiveType::kCount); ++i) {
		// 全てがConfig管理されていれば、未登録はただのバグなのでアサートで落とす
		assert(configs_[i] != nullptr && "Config must be initialized for all primitive types!");

		for (int j = 0; j < static_cast<int>(ShaderStage::kCount); ++j) {
			ShaderStage stage = static_cast<ShaderStage>(j);
			const wchar_t* path = configs_[i]->GetShaderPath(stage);

			// もし「頂点シェーダーはあるが、ピクセルシェーダーはない」といったケースがある場合
			if (path == nullptr || wcslen(path) == 0) {
				continue;
			}

			const wchar_t* profile = (stage == ShaderStage::kVertex) ? L"vs_6_0" : L"ps_6_0";
			shaderBlobs_[i][j] = shaderCompiler_.CompileShader(path, profile);
			assert(shaderBlobs_[i][j] != nullptr && "Shader compilation failed!");
		}
	}
}

void PSOManager::CreateInputLayout()
{

	// 形状ごとのInputElementDescをconfigから取得してキャッシュ
	for (size_t idx = 0; idx < static_cast<size_t>(PrimitiveType::kCount); ++idx) {
		if (configs_[idx]) {
			inputElementsCache_[idx] =
				configs_[idx]->GetInputElements();
		}
	}

	// 形状ごとのInputLayoutDescを構築
	for (int idx = 0; idx < static_cast<int>(PrimitiveType::kCount); ++idx) {
		if(configs_[idx]) {
			inputLayoutDescs_[idx].pInputElementDescs = inputElementsCache_[idx].data();
			inputLayoutDescs_[idx].NumElements = static_cast<UINT>(inputElementsCache_[idx].size());
		}
		
	}
}

ID3D12PipelineState* PSOManager::GetPipelineState(
	ID3D12Device* device,
	PrimitiveType type,
	BlendMode mode,
	D3D12_FILL_MODE fillMode,
	D3D12_CULL_MODE cullMode)
{

	// キーの生成
	size_t key = CalculateHash(type, mode, fillMode, cullMode);

	// キャッシュを検索
	if (psoCache_.count(key)) {
		return psoCache_.at(key).Get();
	}

	// ヒットしなかったら作成
	Microsoft::WRL::ComPtr<ID3D12PipelineState>newPso =
		CreatePSOInternal(device, type, mode, fillMode, cullMode);

	// キャッシュに保存
	psoCache_[key] = newPso;

	// 作成したpsoを返す
	return newPso.Get();

}

Microsoft::WRL::ComPtr<ID3D12PipelineState> PSOManager::CreatePSOInternal(
	ID3D12Device* device,
	PrimitiveType type,
	BlendMode mode,
	D3D12_FILL_MODE fillMode,
	D3D12_CULL_MODE cullMode)
{
	GraphicsPipelineStateBuilder psoBuilder;

	// --- 1. 共通の設定 (Builderを使用) ---
	psoBuilder
		.SetRootSignature(rootSignatures_[static_cast<size_t>(type)].Get())
		.SetInputLayout(inputLayoutDescs_[static_cast<size_t>(type)])
		.SetVertexShader(shaderBlobs_[static_cast<size_t>(type)][static_cast<size_t>(ShaderStage::kVertex)].Get())
		.SetPixelShader(shaderBlobs_[static_cast<size_t>(type)][static_cast<size_t>(ShaderStage::kPixel)].Get())
		.SetDepthStencilViewFormat(dsvFormat_)
		.AddRenderTargetFormat(rtvFormat_)
		.SetBlendMode(mode)
		.SetSampleMask(D3D12_DEFAULT_SAMPLE_MASK);

	// --- 2. ラスタライザーと深度/ステンシルステートのベース設定 ---
	D3D12_RASTERIZER_DESC currentRasterizerDesc = rasterizerDesc_;
	currentRasterizerDesc.FillMode = fillMode;
	currentRasterizerDesc.CullMode = cullMode;
	psoBuilder.SetRasterizerState(currentRasterizerDesc);

	D3D12_DEPTH_STENCIL_DESC currentDepthStencilDesc = depthStencilDescs_[static_cast<size_t>(type)];
	psoBuilder.SetDepthStencilState(currentDepthStencilDesc);

	// --- 3. プリミティブタイプごとの特殊な設定とオーバーライド ---
	size_t idx = static_cast<size_t>(type);
	if (configs_[idx]) {
		configs_[idx]->CustomSetupPSO(psoBuilder, fillMode, cullMode);
		return psoBuilder.Build(device);
	}

	return psoBuilder.Build(device);
}

void PSOManager::WarmUpPSOs(ID3D12Device* device) {
	// 主要な描画タイプの標準設定PSOを起動時に事前生成
	GetPipelineState(device, PrimitiveType::kObject3D, BlendMode::kNone, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_BACK);
	GetPipelineState(device, PrimitiveType::kObject3D, BlendMode::kNormal, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_BACK);
	GetPipelineState(device, PrimitiveType::kSkyBox, BlendMode::kNone, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_BACK);
	GetPipelineState(device, PrimitiveType::kSprite, BlendMode::kNormal, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE);
	GetPipelineState(device, PrimitiveType::kParticle, BlendMode::kAdd, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE);
	GetPipelineState(device, PrimitiveType::kParticle, BlendMode::kNormal, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE);
	GetPipelineState(device, PrimitiveType::kLine, BlendMode::kNone, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE);
	GetPipelineState(device, PrimitiveType::kGpuLightning, BlendMode::kAdd, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE);

	// ポストエフェクトPSO
	GetPipelineState(device, PrimitiveType::kPostEffectFullScreen, BlendMode::kNone, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE);
	GetPipelineState(device, PrimitiveType::kPostEffectRadialBlur, BlendMode::kNone, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE);
	GetPipelineState(device, PrimitiveType::kPostEffectRandomNoise, BlendMode::kNone, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE);
	GetPipelineState(device, PrimitiveType::kPostEffectCRTShutDown, BlendMode::kNone, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE);
	GetPipelineState(device, PrimitiveType::kPostEffectDigitalDissolve, BlendMode::kNone, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE);
	GetPipelineState(device, PrimitiveType::kPostEffectSimpleFade, BlendMode::kNone, D3D12_FILL_MODE_SOLID, D3D12_CULL_MODE_NONE);
}

} // namespace Bonjin
