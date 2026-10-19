#include <NemoEngine/Assets/Model/Model.h>
#include <NemoEngine/NemoEngine.h>

namespace NemoEngine {

Model::Model() = default;

std::size_t Model::GetSubMeshCount() const {
	return subMeshes_.size();
}

Material& Model::GetMaterial(std::size_t index) {
	return subMeshes_.at(index).material;
}

const Material& Model::GetMaterial(std::size_t index) const {
	return subMeshes_.at(index).material;
}

void Model::SetTexture(std::size_t index, Texture texture) {
	subMeshes_.at(index).texture = texture;
}


void Model::SetTextureForAllSubMeshes(Texture texture) {
	for (SubMesh& subMesh : subMeshes_) {
		subMesh.texture = texture;
	}
}

VertexLayout Model::GetVertexLayout(std::size_t index) const {
	return subMeshes_.at(index).meshHandle.GetVertexLayout();
}

void Model::Draw(const Transform& transform) {
	if (!HasVisual()) return;
	NemoEngine::DrawModel(*this, transform);
}

} // namespace NemoEngine
