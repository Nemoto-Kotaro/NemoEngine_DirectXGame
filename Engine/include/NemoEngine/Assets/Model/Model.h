#pragma once
#include <vector>

#include <NemoEngine/Assets/AssetsHandle/AssetsHandle.h>
#include <NemoEngine/Math/Math.h>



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
		std::vector<SubMesh> subMeshes_;
	};



} // namespace NemoEngine
