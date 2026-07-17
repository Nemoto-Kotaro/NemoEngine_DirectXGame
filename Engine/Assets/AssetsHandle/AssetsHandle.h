#pragma once
#include <wrl.h>
#include <d3d12.h>
#include <cstdint>
#include "Engine/Math/Math.h"
#include "Engine/Graphics/PipelineState/PSOType.h"
namespace NemoEngine {

struct MeshResource;
struct MaterialResource;

struct Texture {
	D3D12_GPU_DESCRIPTOR_HANDLE handle;
};

struct MeshHandle {
	MeshResource* GetHandle() const { return handle; };
private:
	MeshResource* handle;
	friend class MeshManager;
};

//これだけHandleではない
//めんどいからここ
struct Material {
	Vector4 color = { 1.0f,1.0f,1.0f,1.0f };
	int32_t enableLighting = false;
	Transform2D uvTransform;
	PSOType psoType = PSOType::Opaque;
};

} // namespace NemoEngine