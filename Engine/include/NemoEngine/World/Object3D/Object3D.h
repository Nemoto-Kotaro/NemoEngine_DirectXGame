#pragma once

#include <string>
#include <memory>
#include <vector>
#include <NemoEngine/Assets/Model/Model.h>
#include <NemoEngine/Math/Transform/Transform.h>
#include <NemoEngine/Physics/Collision/Collider.h>
#include <NemoEngine/Physics/Collision/CollisionInformation.h>

namespace NemoEngine {

// 3D空間の基礎オブジェクト。見た目と当たり判定はどちらも任意。
class Object3D {
public:
	Object3D() = default;
	virtual ~Object3D() = default;
	Object3D(const Object3D&) = delete;
	Object3D& operator=(const Object3D&) = delete;
	Object3D(Object3D&&) = delete;
	Object3D& operator=(Object3D&&) = delete;

	Model& GetModel() { return model_; }
	const Model& GetModel() const { return model_; }
	Transform& GetTransform() { return transform_; }
	const Transform& GetTransform() const { return transform_; }
	// GetTransform() 経由の変更も反映するため、取得時に再計算する。
	Matrix4x4 GetWorldMatrix() const;

	void SetModel(Model model);
	void LoadModel(const std::string& filePath);
	void SetTexture(size_t id, Texture texture);
	void SetTextureForAllSubMeshes(Texture texture);
	void ClearVisual();
	bool HasVisual() const { return model_.HasVisual(); }
	virtual void Draw();

	// 生成した Collider は Object3D が所有し、Transform を共有する。
	Collider& AddCollider(std::unique_ptr<CollisionShape> shape);
	const std::vector<std::unique_ptr<Collider>>& GetColliders() const { return colliders_; }
	virtual void OnCollision(const CollisionInfo&) {}

private:
	Model model_;
	Transform transform_;
	mutable Matrix4x4 worldMatrix_ = MatrixMath::MakeIdentity4x4();
	std::vector<std::unique_ptr<Collider>> colliders_;
};

} // namespace NemoEngine
