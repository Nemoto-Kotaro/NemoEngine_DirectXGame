#pragma once
#include "Engine/Math/Geometry/Geometry.h"

namespace NemoEngine {

Vector3 CalculateIntersectionPoint(const Capsule& capsule, const Plane& plane);

} // namespace NemoEngine