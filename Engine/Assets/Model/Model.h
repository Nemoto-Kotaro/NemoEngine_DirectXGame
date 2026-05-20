#pragma once
#include "d3d12.h"
#include <wrl.h>

#include "Engine/Assets/Texture/Texture.h"
#include "Engine/Math/Math.h"
#include "Engine/Graphics/GraphicsCommon/GraphicsCommon.h"

class Renderer;

//モデルデータ
struct ModelData {
	std::vector<VertexData> vertices;
	MaterialData material;
};


class Model {
	friend class Renderer;
public:

	Model(const std::string& directoryPath, const std::string& filename);
	Vector4 color_ = { 1.0f,1.0f,1.0f ,1.0f };
	Transform2D uvTransform_ = { {1.0f,1.0f},0.0f,{0.0f,0.0f} };

	void MaterialUpdate();

	Texture texture_;
private:

	ModelData modelData_;

	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_;

	VertexData* vertexData_ = nullptr;
	Material* materialData_ = nullptr;
};

