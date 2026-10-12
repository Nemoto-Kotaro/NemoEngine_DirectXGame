#include <NemoEngine/Graphics/Object3D/Object3D.h>
#include <NemoEngine/NemoEngine.h>
#include <utility>

namespace NemoEngine {

void Object3D::SetModel(Model model) {
	model_ = std::move(model);
}

void Object3D::LoadModel(const std::string& filePath) {
	SetModel(ModelLoad(filePath));
}

void Object3D::ClearVisual() {
	model_ = Model{};
}

Matrix4x4 Object3D::GetWorldMatrix() const {
	worldMatrix_ = MakeAffineMatrix(transform_);
	return worldMatrix_;
}

void Object3D::Draw() {
	if (!HasVisual()) return;
	NemoEngine::DrawModel(model_, GetWorldMatrix(), RenderDimension::Render3D);
}

} // namespace NemoEngine
