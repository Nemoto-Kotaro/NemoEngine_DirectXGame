#include <NemoEngine/Physics/Collision/CollisionInformation.h>
#include <NemoEngine/Physics/Collision/Collider.h>
#include <NemoEngine/Math/Math3D/Math3D.h>
#include <cmath>
#include <numbers>
#include <algorithm>


namespace NemoEngine {

Object3D* CollisionInfo::GetSelfObject() const {
	return self ? self->GetOwner() : nullptr;
}

Object3D* CollisionInfo::GetOtherObject() const {
	return other ? other->GetOwner() : nullptr;
}

Vector3 CalculateIntersectionPoint(const Capsule& capsule, const Plane& plane) {
	float denominator = Vector3Math::Dot(capsule.segment.diff, plane.normal);

	if (std::abs(denominator) < 0.00001f) {
		// 平行なので交点なし
		return capsule.segment.origin;
	}

	float offsetDistance = plane.distance;
	// 進行方向に応じて平面を半径分オフセット
	if (denominator < 0.0f) {
		offsetDistance += capsule.radius;
	} else {
		offsetDistance -= capsule.radius;
	}

	float t = (offsetDistance - Vector3Math::Dot(capsule.segment.origin, plane.normal)) / denominator;
	t = std::max(0.0f, std::min(1.0f, t));

	return capsule.segment.origin + capsule.segment.diff * t;
}

} // namespace NemoEngine
