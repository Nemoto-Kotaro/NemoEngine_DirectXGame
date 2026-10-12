#pragma once
#include <NemoEngine/Math/Geometry/Geometry.h>

class Collider;

namespace NemoEngine {

struct CollisionInfo {
	const Collider* self = nullptr;
	const Collider* other = nullptr;
	Vector3 normal{};
	float penetration = 0.0f;
	Vector3 contactPoint{};
};

Vector3 CalculateIntersectionPoint(const Capsule& capsule, const Plane& plane);

} // namespace NemoEngine
