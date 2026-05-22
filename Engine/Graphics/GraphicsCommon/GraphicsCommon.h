#pragma once
#include <cstdint>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include <dxcapi.h>
#include <Windows.h>
#include <vector>
#include <string>

#include "Engine/Math/Math.h"


//警告出たのでデフォルト値追加
//頂点データ
struct VertexData {
	Vector4 position = { 0.0f,0.0f,0.0f,0.0f };
	Vector2 texcoord = { 0.0f,0.0f };
	Vector3 normal = { 0.0f,0.0f, 0.0f };
};

//マテリアル
struct Material {
	Vector4 color;
	int32_t enableLighting;
	float padding[3];
	Matrix4x4 uvTransform;
};

//トランスフォーメーションマトリクス
struct TransformationMatrix {
	Matrix4x4 WVP;
	Matrix4x4 World;
	float padding[32];
};


//マテリアルデータ
struct MaterialData {
	std::string textureFilePath;
};


struct clientSize {
	int32_t clientWidth;
	int32_t clientHeight;

};

struct ShaderCompilerContext {
	IDxcUtils* dxcUtils = nullptr;
	IDxcCompiler3* dxcCompiler = nullptr;
	IDxcIncludeHandler* includeHandler = nullptr;
};

struct GraphicsCommandContext {
	ID3D12GraphicsCommandList* commandList = nullptr;
	ID3D12CommandAllocator* commandAllocator = nullptr;
};

struct FrameContext {
	Microsoft::WRL::ComPtr<ID3D12Resource> backBuffer;
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator;
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList;
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle;
	uint64_t fenceValue = 0;
};

//簡易クラス
struct DescriptorAllocator {
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> heap;
	uint32_t descriptorSize = 0;
	uint32_t currentIndex = 0;

	uint32_t Allocate() {
		return currentIndex++;
	}
};

struct ImGuiInitDesc {
	ID3D12Device* device;
	DXGI_FORMAT rtvFormat;
	uint32_t bufferCount;
	DescriptorAllocator* srvAllocator;
};

//ディスクリプターハンドルの取得関数CPUとGPU
D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(DescriptorAllocator* descriptorAllocator, uint32_t index);
D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(DescriptorAllocator* descriptorAllocator, uint32_t index);

