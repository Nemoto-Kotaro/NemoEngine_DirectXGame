#pragma once
#include "d3d12.h"
#include <wrl.h>

#include "Engine/Assets/Texture/Texture.h"
#include "Engine/Math/Math.h"
#include "Engine/Graphics/GraphicsComponent/GraphicsComponent.h"

//モデルデータ
struct ModelData {
	std::vector<VertexData> vertices;
	MaterialData material;
};

class ModelResource {
public:
	ModelData modelData_;
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_;
	VertexData* vertexData_ = nullptr;
	Material* materialData_ = nullptr;

	void CreateModelResource(const std::string& directoryPath, const std::string& filename);
};


class Model {
	friend class Renderer;
public:
	Model(const std::string& directoryPath, const std::string& filename);
	Vector4 color_ = { 1.0f,1.0f,1.0f ,1.0f };
	Transform2D uvTransform_ = { {1.0f,1.0f},0.0f,{0.0f,0.0f} };
	Transform transform_ = { { 1.0f,1.0f,1.0f },QuaternionMath::Identity(), { 0.0f,0.0f,0.0f } };
	Vector3 rotationEdit_ = QuaternionMath::ToEuler(transform_.rotation);

	RenderLayer layerMask_ = RenderLayer::Layer_Object;
	Texture texture_;


	void MaterialUpdate();
private:
	ModelResource resource_;
};

