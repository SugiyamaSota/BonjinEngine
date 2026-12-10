#include "SrvManager.h"
#include<cassert>

namespace Bonjin {

SrvManager* SrvManager::GetInstance() {
	static SrvManager instance;
	return &instance;
}

void SrvManager::Initialize() {
	if (useCount_ == 0) {
		useCount_ = 1;
	}
}

uint32_t SrvManager::Allocate() {
	assert(useCount_ < kMaxSRVCount);
	uint32_t index = useCount_;
	useCount_++;
	return index;
}

void SrvManager::CreateSrv(uint32_t index, ID3D12Resource* resource, SrvType type, uint32_t numElements, uint32_t stride) {

	auto desc = resource->GetDesc();
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

	switch (type) {
	case SrvType::kTexture2D:
		srvDesc.Format = desc.Format;
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = desc.MipLevels;
		break;

	case SrvType::kTextureCube:
		srvDesc.Format = desc.Format;
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
		srvDesc.TextureCube.MipLevels = desc.MipLevels; // または UINT_MAX
		break;

	case SrvType::kStructuredBuffer:
		srvDesc.Format = DXGI_FORMAT_UNKNOWN;
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
		srvDesc.Buffer.FirstElement = 0;
		srvDesc.Buffer.NumElements = numElements;
		srvDesc.Buffer.StructureByteStride = stride;
		break;

	case SrvType::kDepthTexture:
		srvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = 1;
		break;
	}

	DirectXCommon::GetInstance()->GetDevice()->CreateShaderResourceView(resource, &srvDesc, GetCPUHandle(index));
}
void SrvManager::PreDraw() {
	ID3D12DescriptorHeap* descriptorHeaps[] = { DirectXCommon::GetInstance()->GetSRVDescriptorHeap() };
	DirectXCommon::GetInstance()->GetCommandList()->SetDescriptorHeaps(1, descriptorHeaps);
}

D3D12_CPU_DESCRIPTOR_HANDLE SrvManager::GetCPUHandle(uint32_t index) {
	D3D12_CPU_DESCRIPTOR_HANDLE handle = DirectXCommon::GetInstance()->GetSRVDescriptorHeap()->GetCPUDescriptorHandleForHeapStart();
	handle.ptr += (index * DirectXCommon::GetInstance()->GetSRVSize());
	return handle;
}

D3D12_GPU_DESCRIPTOR_HANDLE SrvManager::GetGPUHandle(uint32_t index) {
	D3D12_GPU_DESCRIPTOR_HANDLE handle = DirectXCommon::GetInstance()->GetSRVDescriptorHeap()->GetGPUDescriptorHandleForHeapStart();
	handle.ptr += (index * DirectXCommon::GetInstance()->GetSRVSize());
	return handle;
}

} // namespace Bonjin
