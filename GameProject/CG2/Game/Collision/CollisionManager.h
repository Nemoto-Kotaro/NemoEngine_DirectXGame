#pragma once
#include <list>
#include "Collider.h"

class CollisionManager {
public:
	void ClearColliders() { colliders_.clear(); };
	void AddColliders(Collider* collider) { colliders_.push_back(collider); };
	void CheckAllCollisions();
	void DebugDraw();
private:
	std::list<Collider*> colliders_;
	void CheckCollisionPair(Collider* colliderA, Collider* colliderB);
};

