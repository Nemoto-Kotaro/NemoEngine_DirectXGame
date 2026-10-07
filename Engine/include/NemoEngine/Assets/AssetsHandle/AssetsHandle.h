#pragma once
#include <wrl.h>
#include <d3d12.h>
#include <cstdint>
#include <NemoEngine/Math/Math.h>
#include <NemoEngine/Graphics/Material/Material.h>
#include <NemoEngine/Graphics/Resources/VertexLayout.h>
#include <string>
namespace NemoEngine {

	struct MeshResource;
	struct MaterialResource;

	struct Texture {
		D3D12_GPU_DESCRIPTOR_HANDLE handle;
	};

	//エンジン側で扱えるプリミティブ
	enum class PrimitiveType : uint32_t {
		Quad,
		Triangle,
		Sphere,
		Cube,
		Cylinder,
	};

	struct MeshHandle {
		MeshResource* GetHandle() const { return handle; };
		VertexLayout GetVertexLayout() const;
	private:
		MeshResource* handle;
		friend class MeshManager;
	};

} // namespace NemoEngine
