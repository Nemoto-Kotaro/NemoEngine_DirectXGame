#pragma once
#include <NemoEngine/Math/Geometry/Geometry.h>

namespace NemoEngine {

class Collider;
class Object3D;

struct CollisionInfo {
	const Collider* self = nullptr;
	const Collider* other = nullptr;
	Vector3 normal{};
	float penetration = 0.0f;
	Vector3 contactPoint{};
	Object3D* GetSelfObject() const;
	Object3D* GetOtherObject() const;
};

Vector3 CalculateIntersectionPoint(const Capsule& capsule, const Plane& plane);

} // namespace NemoEngine
