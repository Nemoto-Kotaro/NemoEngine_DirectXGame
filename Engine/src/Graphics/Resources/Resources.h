#pragma once
#include <cstdint>
#include <d3d12.h>
#include <wrl.h>
#include "Graphics/Resources/VertexTypes.h"
#include "Graphics/Renderer/ShaderData.h"

namespace NemoEngine {
	struct MeshResource {
		VertexLayout vertexLayout_ = VertexLayout::PositionUVNormal;
		Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
		Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
		D3D12_VERTEX_BUFFER_VIEW vertexBufferView_;
		D3D12_INDEX_BUFFER_VIEW indexBufferView_;
		VertexData* vertexData_ = nullptr;
		uint32_t* indexData_ = nullptr;
		uint32_t indexCount = 0;
	};

	struct MaterialResource {
		Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;
		MaterialData* materialData = nullptr;
		MaterialData materialCPUData;
		bool isDirty;
	};
}