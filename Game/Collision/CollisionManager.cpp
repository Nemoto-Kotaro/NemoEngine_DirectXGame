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
	if (!colliderA || !colliderB) return;
	if (!(colliderA->GetMask() & colliderB->GetLayer())) return;
	if (!(colliderB->GetMask() & colliderA->GetLayer())) return;

	Sphere sphereA = { colliderA->GetOwner()->GetWorldTransform().translate,colliderA->GetRadius() };
	Sphere sphereB = { colliderB->GetOwner()->GetWorldTransform().translate,colliderB->GetRadius() };

	if (Intersects(sphereA, sphereB)) {
		colliderA->GetOwner()->OnCollision();
		colliderB->GetOwner()->OnCollision();
	}
}
