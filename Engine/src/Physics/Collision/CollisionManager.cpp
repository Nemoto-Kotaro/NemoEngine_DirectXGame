#include <NemoEngine/Physics/Collision/CollisionManager.h>
#include <NemoEngine/Physics/Collision/CollisionCheck.h>
#include <NemoEngine/World/Object3D/Object3D.h>
#include <algorithm>
#include <cmath>

namespace NemoEngine {

namespace {

CollisionInfo MakeSphereCylinderCollisionInfo(const Collider* sphereCollider, const Collider* cylinderCollider) {
	const Sphere sphere = sphereCollider->GetWorldSphere();
	const Cylinder cylinder = cylinderCollider->GetWorldCylinder();
	const float cylinderTop = cylinder.center.y + cylinder.halfHeight;
	const float cylinderBottom = cylinder.center.y - cylinder.halfHeight;

	Vector3 horizontalDifference = sphere.center - cylinder.center;
	horizontalDifference.y = 0.0f;
	const float horizontalDistance = Vector3Math::Length(horizontalDifference);
	const Vector3 horizontalDirection = horizontalDistance > 0.0001f ? horizontalDifference / horizontalDistance : Vector3{ 1.0f, 0.0f, 0.0f };

	const float closestY = std::clamp(sphere.center.y, cylinderBottom, cylinderTop);
	const float closestRadius = (std::min)(horizontalDistance, cylinder.radius);
	const Vector3 closestPoint = cylinder.center + horizontalDirection * closestRadius + Vector3{ 0.0f, closestY - cylinder.center.y, 0.0f };
	const Vector3 difference = sphere.center - closestPoint;
	const float distance = Vector3Math::Length(difference);

	CollisionInfo collisionInfo;
	collisionInfo.self = sphereCollider;
	collisionInfo.other = cylinderCollider;
	collisionInfo.contactPoint = closestPoint;

	if (distance > 0.0001f) {
		collisionInfo.normal = difference / distance;
		collisionInfo.penetration = (std::max)(0.0f, sphere.radius - distance);
		return collisionInfo;
	}

	const float sideDistance = cylinder.radius - horizontalDistance;
	const float topDistance = cylinderTop - sphere.center.y;
	const float bottomDistance = sphere.center.y - cylinderBottom;
	if (sideDistance <= topDistance && sideDistance <= bottomDistance) {
		collisionInfo.normal = horizontalDirection;
		collisionInfo.penetration = sphere.radius + sideDistance;
		collisionInfo.contactPoint = cylinder.center + horizontalDirection * cylinder.radius + Vector3{ 0.0f, sphere.center.y - cylinder.center.y, 0.0f };
	} else if (topDistance <= bottomDistance) {
		collisionInfo.normal = { 0.0f, 1.0f, 0.0f };
		collisionInfo.penetration = sphere.radius + topDistance;
		collisionInfo.contactPoint = { sphere.center.x, cylinderTop, sphere.center.z };
	} else {
		collisionInfo.normal = { 0.0f, -1.0f, 0.0f };
		collisionInfo.penetration = sphere.radius + bottomDistance;
		collisionInfo.contactPoint = { sphere.center.x, cylinderBottom, sphere.center.z };
	}

	return collisionInfo;
}

CollisionInfo MakeCollisionInfo(const Collider* self, const Collider* other) {
	if (self->GetShapeType() == CollisionShapeType::Sphere && other->GetShapeType() == CollisionShapeType::Sphere) {
		const Sphere selfSphere = self->GetWorldSphere();
		const Sphere otherSphere = other->GetWorldSphere();
		const Vector3 difference = selfSphere.center - otherSphere.center;
		const float distance = Vector3Math::Length(difference);
		const Vector3 normal = distance > 0.0001f ? difference / distance : Vector3{ 1.0f, 0.0f, 0.0f };
		return { self, other, normal,
			(std::max)(0.0f, selfSphere.radius + otherSphere.radius - distance),
			otherSphere.center + normal * otherSphere.radius };
	}

	if (self->GetShapeType() == CollisionShapeType::Sphere && other->GetShapeType() == CollisionShapeType::Cylinder) {
		return MakeSphereCylinderCollisionInfo(self, other);
	}

	if (self->GetShapeType() == CollisionShapeType::Cylinder && other->GetShapeType() == CollisionShapeType::Sphere) {
		CollisionInfo collisionInfo = MakeSphereCylinderCollisionInfo(other, self);
		collisionInfo.self = self;
		collisionInfo.other = other;
		collisionInfo.normal = -collisionInfo.normal;
		return collisionInfo;
	}

	return { self, other };
}

bool IntersectsSphereRing(const Sphere& sphere, const Ring& ring) {
	const Vector3 difference = sphere.center - ring.center;
	const float horizontalDistance = std::sqrt(difference.x * difference.x + difference.z * difference.z);
	const float closestRadius = std::clamp(horizontalDistance, ring.innerRadius, ring.outerRadius);
	const float outsideRing = std::abs(horizontalDistance - closestRadius);
	const float outsideHeight = (std::max)(std::abs(difference.y) - ring.halfHeight, 0.0f);
	return outsideRing * outsideRing + outsideHeight * outsideHeight <= sphere.radius * sphere.radius;
}

}

void CollisionManager::AddObject(Object3D& object) {
	for (const auto& collider : object.GetColliders()) {
		AddCollider(*collider);
	}
}

std::vector<CollisionInfo> CollisionManager::CheckAllCollisions() const {
	std::vector<CollisionInfo> results;
	for (std::size_t i = 0; i < colliders_.size(); ++i) {
		for (std::size_t j = i + 1; j < colliders_.size(); ++j) {
			if (colliders_[i] && colliders_[j] && colliders_[i] != colliders_[j]) {
				CheckCollisionPair(*colliders_[i], *colliders_[j], results);
			}
		}
	}




	return results;
}

std::vector<CollisionInfo> CollisionManager::CheckAndNotify() const {
	auto results = CheckAllCollisions();
	for (const CollisionInfo& info : results) {
		if (Object3D* owner = info.GetSelfObject()) {
			owner->OnCollision(info);
		}
	}




	return results;
}

void CollisionManager::CheckCollisionPair(const Collider& colliderA, const Collider& colliderB, std::vector<CollisionInfo>& results) const {
	if (!colliderA.IsEnabled() || !colliderB.IsEnabled()) {
		return;
	}

	if (colliderA.GetOwner() && colliderA.GetOwner() == colliderB.GetOwner()) {
		return;
	}

	if (!(colliderA.GetMask() & colliderB.GetLayer())) {
		return;
	}

	if (!(colliderB.GetMask() & colliderA.GetLayer())) {
		return;
	}

	if (!colliderA.GetShape() || !colliderB.GetShape()) {
		return;
	}

	bool isHit = false;
	const CollisionShapeType shapeA = colliderA.GetShapeType();
	const CollisionShapeType shapeB = colliderB.GetShapeType();

	if (shapeA == CollisionShapeType::Sphere && shapeB == CollisionShapeType::Sphere) {
		isHit = Intersects(colliderA.GetWorldSphere(), colliderB.GetWorldSphere());
	} else if (shapeA == CollisionShapeType::Sphere && shapeB == CollisionShapeType::Cylinder) {
		isHit = Intersects(colliderA.GetWorldSphere(), colliderB.GetWorldCylinder());
	} else if (shapeA == CollisionShapeType::Cylinder && shapeB == CollisionShapeType::Sphere) {
		isHit = Intersects(colliderA.GetWorldCylinder(), colliderB.GetWorldSphere());
	} else if (shapeA == CollisionShapeType::Cylinder && shapeB == CollisionShapeType::Cylinder) {
		isHit = Intersects(colliderA.GetWorldCylinder(), colliderB.GetWorldCylinder());
	} else if (shapeA == CollisionShapeType::Sphere && shapeB == CollisionShapeType::Ring) {
		isHit = IntersectsSphereRing(colliderA.GetWorldSphere(), colliderB.GetWorldRing());
	} else if (shapeA == CollisionShapeType::Ring && shapeB == CollisionShapeType::Sphere) {
		isHit = IntersectsSphereRing(colliderB.GetWorldSphere(), colliderA.GetWorldRing());
	} else if (shapeA == CollisionShapeType::Sphere && shapeB == CollisionShapeType::AABB) {
		isHit = Intersects(colliderA.GetWorldSphere(), colliderB.GetWorldAABB());
	} else if (shapeA == CollisionShapeType::AABB && shapeB == CollisionShapeType::Sphere) {
		isHit = Intersects(colliderA.GetWorldAABB(), colliderB.GetWorldSphere());
	} else if (shapeA == CollisionShapeType::Cylinder && shapeB == CollisionShapeType::AABB) {
		isHit = Intersects(colliderA.GetWorldCylinder(), colliderB.GetWorldAABB());
	} else if (shapeA == CollisionShapeType::AABB && shapeB == CollisionShapeType::Cylinder) {
		isHit = Intersects(colliderA.GetWorldAABB(), colliderB.GetWorldCylinder());
	} else if (shapeA == CollisionShapeType::AABB && shapeB == CollisionShapeType::AABB) {
		isHit = Intersects(colliderA.GetWorldAABB(), colliderB.GetWorldAABB());
	}

	if (isHit) {
		results.push_back(MakeCollisionInfo(&colliderA, &colliderB));
		results.push_back(MakeCollisionInfo(&colliderB, &colliderA));
	}

}

} // namespace NemoEngine
