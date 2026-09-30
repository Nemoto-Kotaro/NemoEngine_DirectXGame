#pragma once
#include <wrl.h>
#include <d3d12.h>
#include <cstdint>
#include <NemoEngine/Math/Math.h>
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
		Tunnel,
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
		int32_t enableLighting = true;
		Transform2D uvTransform;
		// resources/PipelineStates 内の PSO JSON の name を指定する。
		std::string psoName = "Opaque";
	};

} // namespace NemoEngine
