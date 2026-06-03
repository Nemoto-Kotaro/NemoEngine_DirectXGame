#pragma once
#include <wrl.h>
#include <d3d12.h>
#include <cstdint>
#include "Engine/Math/Math.h"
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
	Vector4 color;
	int32_t enableLighting;
	Transform2D uvTransform;
};