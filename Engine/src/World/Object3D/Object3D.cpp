#include <NemoEngine/World/Object3D/Object3D.h>
#include <NemoEngine/NemoEngine.h>
#include <NemoEngine/Tools/Debug/CollisionDebugDrawer/CollisionDebugDrawer.h>
#include <utility>

namespace NemoEngine {

void Object3D::SetModel(Model model) {
	model_ = std::move(model);
}

void Object3D::LoadModel(const std::string& filePath) {
	SetModel(ModelLoad(filePath));
}


void Object3D::SetTexture(size_t id, Texture texture) {
	model_.SetTexture(id, texture);
}

void Object3D::SetTextureForAllSubMeshes(Texture texture) {
	model_.SetTextureForAllSubMeshes(texture);
}

void Object3D::ClearVisual() {
	model_ = Model{};
}

Collider& Object3D::AddCollider(std::unique_ptr<CollisionShape> shape) {
	auto collider = std::make_unique<Collider>();
	collider->SetShape(std::move(shape));
	collider->SetOwner(this, &transform_);
	Collider& result = *collider;
	colliders_.push_back(std::move(collider));
	return result;
}

Matrix4x4 Object3D::GetWorldMatrix() const {
	worldMatrix_ = MakeAffineMatrix(transform_);
	return worldMatrix_;
}

void Object3D::Update() {
	OnUpdate();
}

void Object3D::Draw() {
	OnDraw();
#ifdef NEMO_DEV_TOOLS
	static CollisionDebugDrawer debugDrawer;
	for (const auto& collider : colliders_) {
		debugDrawer.Draw(*collider);
	}
#endif
}

} // namespace NemoEngine
