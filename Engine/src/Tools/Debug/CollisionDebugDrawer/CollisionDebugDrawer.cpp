#include <NemoEngine/Tools/Debug/CollisionDebugDrawer/CollisionDebugDrawer.h>
#include <NemoEngine/NemoEngine.h>

namespace NemoEngine {

void CollisionDebugDrawer::InitializeModels() {
	if (initialized_) return;
	sphereModel_ = CreatePrimitiveModel(PrimitiveType::Sphere);
	cylinderModel_ = CreatePrimitiveModel(PrimitiveType::Cylinder);
	cubeModel_ = CreatePrimitiveModel(PrimitiveType::Cube);
	sphereModel_.GetMaterial(0).color = { 0.1f, 1.0f, 0.2f, 0.55f };
	cylinderModel_.GetMaterial(0).color = { 0.1f, 1.0f, 0.2f, 0.55f };
	cubeModel_.GetMaterial(0).color = { 0.1f, 1.0f, 0.2f, 0.55f };
	initialized_ = true;
}

void CollisionDebugDrawer::Draw(const CollisionManager& collisions) {
#ifdef NEMO_DEV_TOOLS
	for (const Collider* collider : collisions.GetColliders()) {
		if (collider) Draw(*collider);
	}
#else
	(void)collisions;
#endif
}

void CollisionDebugDrawer::Draw(const Collider& collider) {
#ifdef NEMO_DEV_TOOLS
	if (!collider.IsEnabled() || !collider.GetShape()) return;
	InitializeModels();

	Transform transform = Transform::Identity();
	Model* model = nullptr;
	switch (collider.GetShapeType()) {
	case CollisionShapeType::Sphere: {
		const Sphere sphere = collider.GetWorldSphere();
		transform.scale = { sphere.radius, sphere.radius, sphere.radius };
		transform.translate = sphere.center;
		model = &sphereModel_;
		break;
	}
	case CollisionShapeType::Cylinder: {
		const Cylinder cylinder = collider.GetWorldCylinder();
		transform.scale = { cylinder.radius, cylinder.halfHeight, cylinder.radius };
		transform.translate = cylinder.center;
		model = &cylinderModel_;
		break;
	}
	case CollisionShapeType::Ring: {
		// 輪専用の表示はまだないため、外周の円柱で代用する。
		const Ring ring = collider.GetWorldRing();
		transform.scale = { ring.outerRadius, ring.halfHeight, ring.outerRadius };
		transform.translate = ring.center;
		model = &cylinderModel_;
		break;
	}
	case CollisionShapeType::AABB: {
		const AABB aabb = collider.GetWorldAABB();
		transform.scale = (aabb.max - aabb.min) / 2.0f;
		transform.translate = (aabb.min + aabb.max) / 2.0f;
		model = &cubeModel_;
		break;
	}
	}
	if (model) DrawDebugWire(*model, transform);
#else
	(void)collider;
#endif
}

} // namespace NemoEngine
