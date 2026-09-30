#pragma once
#include <NemoEngine/Math/Geometry/Geometry.h>

namespace NemoEngine {

bool Intersects(const Sphere& s1, const Sphere& s2);

bool Intersects(const Sphere& sphere, const Cylinder& cylinder);
bool Intersects(const Cylinder& cylinder, const Sphere& sphere);

bool Intersects(const Cylinder& cylinderA, const Cylinder& cylinderB);

bool Intersects(const Cylinder& cylinder, const AABB& aabb);
bool Intersects(const AABB& aabb, const Cylinder& cylinder);

bool Intersects(const Sphere& sphere, const Plane& plane);
bool Intersects(const Plane& plane, const Sphere& sphere);

bool Intersects(const Segment& segment, const Plane& plane);
bool Intersects(const Plane& plane, const Segment& segment);

bool Intersects(const Ray& ray, const Plane& plane);
bool Intersects(const Plane& plane, const Ray& ray);

bool Intersects(const Triangle& triangle, const Segment& segment);
bool Intersects(const Segment& segment, const Triangle& triangle);

bool Intersects(const Triangle& triangle, const Ray& ray);
bool Intersects(const Ray& ray, const Triangle& triangle);

bool Intersects(const Triangle& triangle, const Line& line);
bool Intersects(const Line& line, const Triangle& triangle);

bool Intersects(const AABB& a, const AABB& b);

bool Intersects(const AABB& aabb, const Sphere& sphere);
bool Intersects(const Sphere& sphere, const AABB& aabb);

bool Intersects(const AABB& aabb, const Segment& segment);
bool Intersects(const Segment& segment, const AABB& aabb);

bool Intersects(const AABB& aabb, const Ray& ray);
bool Intersects(const Ray& ray, const AABB& aabb);

bool Intersects(const AABB& aabb, const Line& line);
bool Intersects(const Line& line, const AABB& aabb);

bool Intersects(const OBB& obb, const Sphere& sphere);
bool Intersects(const Sphere& sphere, const OBB& obb);

bool Intersects(const OBB& obb, const Segment& segment);
bool Intersects(const Segment& segment, const OBB& obb);

bool Intersects(const OBB& obb, const Ray& ray);
bool Intersects(const Ray& ray, const OBB& obb);

bool Intersects(const OBB& obb, const Line& line);
bool Intersects(const Line& line, const OBB& obb);

bool Intersects(const OBB& obbA, const OBB& obbB);

bool Intersects(const Capsule& capsule, const Plane& plane);
bool Intersects(const Plane& plane,const Capsule& capsule);

} // namespace NemoEngine
