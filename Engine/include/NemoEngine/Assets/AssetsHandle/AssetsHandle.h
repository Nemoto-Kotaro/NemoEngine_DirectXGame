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

	struct TextureMetadata {
		uint32_t width = 0;
		uint32_t height = 0;
		uint32_t mipLevels = 0;
	};

	struct Texture {
		D3D12_GPU_DESCRIPTOR_HANDLE handle{};
		TextureMetadata metadata{};
		const TextureMetadata& GetMetadata() const { return metadata; }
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
