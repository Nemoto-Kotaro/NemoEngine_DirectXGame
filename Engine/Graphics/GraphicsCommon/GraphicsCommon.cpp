#include "GraphicsCommon.h"
#include <cassert>



//ディスクリプターハンドルの取得CPU
D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(DescriptorAllocator* descriptorAllocator, uint32_t index) {
	D3D12_CPU_DESCRIPTOR_HANDLE handleCPU = descriptorAllocator->heap->GetCPUDescriptorHandleForHeapStart();
	handleCPU.ptr += (descriptorAllocator->descriptorSize * index);
	return handleCPU;
}

//ディスクリプターハンドルの取得GPU
D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(DescriptorAllocator* descriptorAllocator,uint32_t index) {
	D3D12_GPU_DESCRIPTOR_HANDLE handleGPU = descriptorAllocator->heap->GetGPUDescriptorHandleForHeapStart();
	handleGPU.ptr += (descriptorAllocator->descriptorSize * index);
	return handleGPU;
}

