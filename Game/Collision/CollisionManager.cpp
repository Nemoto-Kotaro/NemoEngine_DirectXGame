#include "CollisionManager.h"
#include "../Object/GameObject.h"

using namespace NemoEngine;

void CollisionManager::CheckAllCollisions() {
	auto itrA = colliders_.begin();
	for (; itrA != colliders_.end(); ++itrA) {
		Collider* colliderA = *itrA;

		auto itrB = itrA;
		itrB++;
		for (; itrB != colliders_.end(); ++itrB) {
			Collider* colliderB = *itrB;
			CheckCollisionPair(colliderA,colliderB);
		}
	}
}

void CollisionManager::CheckCollisionPair(Collider* colliderA, Collider* colliderB) {
	if (!colliderA || !colliderB || !colliderA->IsEnabled() || !colliderB->IsEnabled()) return;
	if (!(colliderA->GetMask() & colliderB->GetLayer())) return;
	if (!(colliderB->GetMask() & colliderA->GetLayer())) return;
	if (!colliderA->GetShape() || !colliderB->GetShape()) return;

	bool isHit = false;
	const CollisionShapeType shapeA = colliderA->GetShapeType();
	const CollisionShapeType shapeB = colliderB->GetShapeType();

	if (shapeA == CollisionShapeType::Sphere && shapeB == CollisionShapeType::Sphere) {
		isHit = Intersects(colliderA->GetWorldSphere(), colliderB->GetWorldSphere());
	} else if (shapeA == CollisionShapeType::Sphere && shapeB == CollisionShapeType::Cylinder) {
		isHit = Intersects(colliderA->GetWorldSphere(), colliderB->GetWorldCylinder());
	} else if (shapeA == CollisionShapeType::Cylinder && shapeB == CollisionShapeType::Sphere) {
		isHit = Intersects(colliderA->GetWorldCylinder(), colliderB->GetWorldSphere());
	} else if (shapeA == CollisionShapeType::Cylinder && shapeB == CollisionShapeType::Cylinder) {
		isHit = Intersects(colliderA->GetWorldCylinder(), colliderB->GetWorldCylinder());
	} else if (shapeA == CollisionShapeType::Sphere && shapeB == CollisionShapeType::AABB) {
		isHit = Intersects(colliderA->GetWorldSphere(), colliderB->GetWorldAABB());
	} else if (shapeA == CollisionShapeType::AABB && shapeB == CollisionShapeType::Sphere) {
		isHit = Intersects(colliderA->GetWorldAABB(), colliderB->GetWorldSphere());
	} else if (shapeA == CollisionShapeType::Cylinder && shapeB == CollisionShapeType::AABB) {
		isHit = Intersects(colliderA->GetWorldCylinder(), colliderB->GetWorldAABB());
	} else if (shapeA == CollisionShapeType::AABB && shapeB == CollisionShapeType::Cylinder) {
		isHit = Intersects(colliderA->GetWorldAABB(), colliderB->GetWorldCylinder());
	} else if (shapeA == CollisionShapeType::AABB && shapeB == CollisionShapeType::AABB) {
		isHit = Intersects(colliderA->GetWorldAABB(), colliderB->GetWorldAABB());
	}

	if (isHit) {
		colliderA->GetOwner()->OnCollision();
		colliderB->GetOwner()->OnCollision();
	}
}

void CollisionManager::DebugDraw() {
#ifdef _DEBUG
	for (Collider* collider : colliders_) {
		if (collider) {
			collider->DebugDraw();
		}
	}
#endif
}
