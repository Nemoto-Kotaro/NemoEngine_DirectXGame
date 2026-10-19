#pragma once
#include <cstddef>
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
		friend class AssetsManager;
	public:
		Model();

		std::size_t GetSubMeshCount() const;
		Material& GetMaterial(std::size_t index);
		const Material& GetMaterial(std::size_t index) const;
		void SetTexture(std::size_t index, Texture texture);
		void SetTextureForAllSubMeshes(Texture texture);
		VertexLayout GetVertexLayout(std::size_t index) const;
		bool HasVisual() const { return !subMeshes_.empty(); }
		void Draw(const Transform& transform);

	private:
		std::vector<SubMesh> subMeshes_;
	};



} // namespace NemoEngine
