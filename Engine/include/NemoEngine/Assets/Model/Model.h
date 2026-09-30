#pragma once
#include "d3d12.h"
#include <wrl.h>
#include <vector>

#include <NemoEngine/Assets/AssetsHandle/AssetsHandle.h>
#include <NemoEngine/Math/Math.h>
#include <NemoEngine/Graphics/GraphicsComponent/GraphicsComponent.h>



namespace NemoEngine {

	struct SubMesh {
		MeshHandle meshHandle;
		Material material;
		Texture texture;
	};

	class Model {
		friend class Renderer;
	public:
		Model();
		RenderLayer layerMask_ = RenderLayer::Layer_Object;
		std::vector<SubMesh> subMeshes_;
	};



} // namespace NemoEngine
