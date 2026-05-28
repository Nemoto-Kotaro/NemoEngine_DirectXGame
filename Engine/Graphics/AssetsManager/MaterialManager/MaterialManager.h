#pragma once
#include "Engine/Graphics/GraphicsComponent/GraphicsComponent.h"
#include <unordered_map>
#include <string>


//作りかけ。マテリアル共通化はまだ
struct MaterialResource {
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;
};

class MaterialManager {
private:
	std::unordered_map<std::string, MaterialResource> materials_;


};

