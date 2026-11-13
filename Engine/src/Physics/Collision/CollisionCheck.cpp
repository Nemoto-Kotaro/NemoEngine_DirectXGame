#include <NemoEngine/Physics/Collision/CollisionCheck.h>
#include <NemoEngine/Math/Math3D/Math3D.h>
#include <cmath>
#include <numbers>
#include <algorithm>




//==============球と球の当たり判定==============
namespace NemoEngine {

bool Intersects(const Sphere& s1, const Sphere& s2) {
	float distance = Vector3Math::Length(s2.center - s1.center);
	if (distance <= s1.radius + s2.radius) {
		return true;
	}

	return false;
}

//==============球とY軸固定円柱の当たり判定==============
bool Intersects(const Sphere& sphere, const Cylinder& cylinder) {
	const Vector3 relative = sphere.center - cylinder.center;

	// 円柱の側面からのXZ距離。半径内なら0、外側なら側面までの距離を使う。
	const float horizontalDistanceSq = relative.x * relative.x + relative.z * relative.z;
	const float horizontalDistance = std::sqrt(horizontalDistanceSq);
	const float outsideRadius = (std::max)(horizontalDistance - cylinder.radius, 0.0f);

	// 円柱の上下端からの距離。高さ範囲内なら0。
	const float outsideHeight = (std::max)(std::abs(relative.y) - cylinder.halfHeight, 0.0f);

	return outsideRadius * outsideRadius + outsideHeight * outsideHeight <= sphere.radius * sphere.radius;
}

bool Intersects(const Cylinder& cylinder, const Sphere& sphere) {
	return Intersects(sphere, cylinder);
}

//==============Y軸固定円柱同士の当たり判定==============
bool Intersects(const Cylinder& cylinderA, const Cylinder& cylinderB) {
	const Vector3 difference = cylinderB.center - cylinderA.center;
	const float horizontalDistanceSq = difference.x * difference.x + difference.z * difference.z;
	const float combinedRadius = cylinderA.radius + cylinderB.radius;
	const bool overlapsHorizontally = horizontalDistanceSq <= combinedRadius * combinedRadius;
	const bool overlapsVertically = std::abs(difference.y) <= cylinderA.halfHeight + cylinderB.halfHeight;

	return overlapsHorizontally && overlapsVertically;
}

//==============Y軸固定円柱とAABBの当たり判定==============
bool Intersects(const Cylinder& cylinder, const AABB& aabb) {
	// Y方向の範囲が重ならなければ、XZ方向に関係なく非接触。
	if (cylinder.center.y + cylinder.halfHeight < aabb.min.y ||
		cylinder.center.y - cylinder.halfHeight > aabb.max.y) {
		return false;
	}

	// XZ平面で「円と長方形」の最近接点を取り、円柱の側面との接触を調べる。
	const float closestX = std::clamp(cylinder.center.x, aabb.min.x, aabb.max.x);
	const float closestZ = std::clamp(cylinder.center.z, aabb.min.z, aabb.max.z);
	const float dx = cylinder.center.x - closestX;
	const float dz = cylinder.center.z - closestZ;
	return dx * dx + dz * dz <= cylinder.radius * cylinder.radius;
}

bool Intersects(const AABB& aabb, const Cylinder& cylinder) {
	return Intersects(cylinder, aabb);
}


//==============球と平面の当たり判定==============
bool Intersects(const Sphere& sphere, const Plane& plane) {
	float distance = std::abs(Vector3Math::Dot(plane.normal, sphere.center) - plane.distance);
	if (distance <= sphere.radius) {
		return true;
	}

	return false;
}


bool Intersects(const Plane& plane, const Sphere& sphere) {
	return Intersects(sphere, plane);
}


//==============線と平面の当たり判定==============

float GetIntersectionT(const Vector3& origin, const Vector3& diff, const Plane& plane) {
	float dot = Vector3Math::Dot(plane.normal, diff);

	//平行なら当たっていない
	if (dot == 0.0f) {
		return false;
	}

	return (plane.distance - Vector3Math::Dot(origin, plane.normal)) / dot;
}


bool Intersects(const Segment& segment, const Plane& plane) {
	float t = GetIntersectionT(segment.origin, segment.diff, plane);

	//線分なのでt0.0f~1.0fで当たり
	if (t >= 0.0f && t <= 1.0f) {
		return true;
	}

	return false;
}


bool Intersects(const Plane& plane, const Segment& segment) {
	return Intersects(segment, plane);
}

bool Intersects(const Ray& ray, const Plane& plane) {
	float t = GetIntersectionT(ray.origin, ray.diff, plane);

	//半直線なのでt0.0f>=で当たり
	if (t >= 0.0f) {
		return true;
	}

	return false;
}

bool Intersects(const Plane& plane, const Ray& ray) {
	return Intersects(ray, plane);
}

//==============線と三角形の当たり判定==============

float GetIntersectionT(const Vector3& origin, const Vector3& diff, const Triangle& triangle, Vector3 normal) {
	float distance = Vector3Math::Dot(triangle.vertices[1], normal);

	Plane trianglePlane = { normal ,distance };

	float dot = Vector3Math::Dot(trianglePlane.normal, diff);

	//平行なら当たっていない
	if (dot == 0.0f) {
		return -1.0f;
	}

	return (trianglePlane.distance - Vector3Math::Dot(origin, trianglePlane.normal)) / dot;
}

bool Intersects(const Triangle& triangle, const Segment& segment) {
	Vector3 normal = Vector3Math::Normalize(Vector3Math::Cross(triangle.vertices[1] - triangle.vertices[0], triangle.vertices[2] - triangle.vertices[1]));
	float t = GetIntersectionT(segment.origin, segment.diff, triangle, normal);

	//線分なのでt0.0f~1.0f当たり、当たっていない場合は即返す
	if (!(t >= 0.0f && t <= 1.0f)) {
		return false;
	}

	Vector3 collisionPoint = segment.origin + (segment.diff * t);
	Vector3 cross01 = Vector3Math::Cross(triangle.vertices[1] - triangle.vertices[0], collisionPoint - triangle.vertices[0]);
	Vector3 cross12 = Vector3Math::Cross(triangle.vertices[2] - triangle.vertices[1], collisionPoint - triangle.vertices[1]);
	Vector3 cross20 = Vector3Math::Cross(triangle.vertices[0] - triangle.vertices[2], collisionPoint - triangle.vertices[2]);

	if (Vector3Math::Dot(cross01, normal) >= 0.0f && Vector3Math::Dot(cross12, normal) >= 0.0f && Vector3Math::Dot(cross20, normal) >= 0.0f) {
		return true;
	}

	return false;
}


bool Intersects(const Segment& segment, const Triangle& triangle) {
	return Intersects(triangle, segment);
}

bool Intersects(const Triangle& triangle, const Ray& ray) {
	Vector3 normal = Vector3Math::Normalize(Vector3Math::Cross(triangle.vertices[1] - triangle.vertices[0], triangle.vertices[2] - triangle.vertices[1]));
	float t = GetIntersectionT(ray.origin, ray.diff, triangle, normal);

	//半直線なのでt0.0f>=当たり、当たっていない場合は即返す
	if (!(t >= 0.0f)) {
		return false;
	}

	Vector3 collisionPoint = ray.origin + (ray.diff * t);
	Vector3 cross01 = Vector3Math::Cross(triangle.vertices[1] - triangle.vertices[0], collisionPoint - triangle.vertices[0]);
	Vector3 cross12 = Vector3Math::Cross(triangle.vertices[2] - triangle.vertices[1], collisionPoint - triangle.vertices[1]);
	Vector3 cross20 = Vector3Math::Cross(triangle.vertices[0] - triangle.vertices[2], collisionPoint - triangle.vertices[2]);

	if (Vector3Math::Dot(cross01, normal) >= 0.0f && Vector3Math::Dot(cross12, normal) >= 0.0f && Vector3Math::Dot(cross20, normal) >= 0.0f) {
		return true;
	}

	return false;
}


bool Intersects(const Ray& ray, const Triangle& triangle) {
	return Intersects(triangle, ray);
}

bool Intersects(const Triangle& triangle, const Line& line) {
	Vector3 normal = Vector3Math::Normalize(Vector3Math::Cross(triangle.vertices[1] - triangle.vertices[0], triangle.vertices[2] - triangle.vertices[1]));
	float t = GetIntersectionT(line.origin, line.diff, triangle, normal);
	Vector3 collisionPoint = line.origin + (line.diff * t);

	Vector3 cross01 = Vector3Math::Cross(triangle.vertices[1] - triangle.vertices[0], collisionPoint - triangle.vertices[0]);
	Vector3 cross12 = Vector3Math::Cross(triangle.vertices[2] - triangle.vertices[1], collisionPoint - triangle.vertices[1]);
	Vector3 cross20 = Vector3Math::Cross(triangle.vertices[0] - triangle.vertices[2], collisionPoint - triangle.vertices[2]);

	if (Vector3Math::Dot(cross01, normal) >= 0.0f && Vector3Math::Dot(cross12, normal) >= 0.0f && Vector3Math::Dot(cross20, normal) >= 0.0f) {
		return true;
	}

	return false;
}


bool Intersects(const Line& line, const Triangle& triangle) {
	return Intersects(triangle, line);
}


//==============AABB同士の当たり判定==============
bool Intersects(const AABB& a, const AABB& b) {
	if ((a.min.x <= b.max.x && a.max.x >= b.min.x) &&
		(a.min.y <= b.max.y && a.max.y >= b.min.y) &&
		(a.min.z <= b.max.z && a.max.z >= b.min.z)) {
		return true;
	}

	return false;
}


//==============AABBと球の当たり判定==============

bool Intersects(const AABB& aabb, const Sphere& sphere) {
	//最近接点を求める
	Vector3 closestPoint{ std::clamp(sphere.center.x,aabb.min.x,aabb.max.x),std::clamp(sphere.center.y,aabb.min.y,aabb.max.y),std::clamp(sphere.center.z,aabb.min.z,aabb.max.z) };

	float distance = Vector3Math::Length(closestPoint - sphere.center);
	if (distance <= sphere.radius) {
		return true;
	}

	return false;
}

bool Intersects(const Sphere& sphere, const AABB& aabb) {
	return Intersects(aabb, sphere);
}


//==============AABBと線の当たり判定==============
struct Interval {
	float min;
	float max;
};

Interval GetIntersectionT(const Vector3& lineOrigin, const Vector3& lineDiff, const AABB& aabb) {
	struct T {
		float min[3];
		float max[3];
	};


	float origin[3] = { lineOrigin.x, lineOrigin.y, lineOrigin.z };
	float diff[3] = { lineDiff.x,   lineDiff.y,   lineDiff.z };

	float minAABB[3] = { aabb.min.x, aabb.min.y, aabb.min.z };
	float maxAABB[3] = { aabb.max.x, aabb.max.y, aabb.max.z };

	T t;
	for (int i = 0; i < 3; i++) {
		if (diff[i] == 0.0f) {
			//平行かつ外
			if (origin[i] < minAABB[i] || origin[i] > maxAABB[i]) {
				return { std::numeric_limits<float>::infinity(),
		 -std::numeric_limits<float>::infinity() };
			}

			//上記で返らない場合は平行かつ内
			t.min[i] = -std::numeric_limits<float>::infinity();
			t.max[i] = std::numeric_limits<float>::infinity();
			continue;
		}

		t.min[i] = (minAABB[i] - origin[i]) / diff[i];
		t.max[i] = (maxAABB[i] - origin[i]) / diff[i];
	}

	Vector3 tNear = { std::min(t.min[0],t.max[0]),std::min(t.min[1],t.max[1]) ,std::min(t.min[2],t.max[2]) };
	Vector3 tFar = { std::max(t.min[0],t.max[0]),std::max(t.min[1],t.max[1]) ,std::max(t.min[2],t.max[2]) };

	Interval result;
	result.min = std::max(std::max(tNear.x, tNear.y), tNear.z);
	result.max = std::min(std::min(tFar.x, tFar.y), tFar.z);
	return result;
}

bool Intersects(const AABB& aabb, const Segment& segment) {
	Interval t = GetIntersectionT(segment.origin, segment.diff, aabb);

	if (t.min <= t.max && t.max >= 0.0f && t.min <= 1.0f) {
		return true;
	}

	return false;
}

bool Intersects(const Segment& segment, const AABB& aabb) {
	return Intersects(aabb, segment);
}

bool Intersects(const AABB& aabb, const Ray& ray) {
	Interval t = GetIntersectionT(ray.origin, ray.diff, aabb);

	if (t.min <= t.max && t.max >= 0.0f) {
		return true;
	}

	return false;
}

bool Intersects(const Ray& ray, const AABB& aabb) {
	return Intersects(aabb, ray);
}

bool Intersects(const AABB& aabb, const Line& line) {
	Interval t = GetIntersectionT(line.origin, line.diff, aabb);

	if (t.min <= t.max) {
		return true;
	}

	return false;
}

bool Intersects(const Line& line, const AABB& aabb) {
	return Intersects(aabb, line);
}


//==============OBBと球の当たり判定==============


bool Intersects(const OBB& obb, const Sphere& sphere) {
	Vector3 centerInOBBLocalSpace = TransformCoord(sphere.center, InverseOBBMatrix(obb));

	AABB aabbOBBLocal{ -obb.size,obb.size };

	Sphere sphereOBBLocal{ centerInOBBLocalSpace,sphere.radius };

	return Intersects(aabbOBBLocal, sphereOBBLocal);
}

bool Intersects(const Sphere& sphere, const OBB& obb) {
	return Intersects(obb, sphere);
}


//==============OBBと線分の当たり判定==============

bool Intersects(const OBB& obb, const Segment& segment) {
	Matrix4x4 InverseOBB = InverseOBBMatrix(obb);
	Vector3 localOrigin = TransformCoord(segment.origin, InverseOBB);
	Vector3 localEnd = TransformCoord(segment.origin + segment.diff, InverseOBB);
	AABB localAABB{ -obb.size,obb.size };

	Segment localSegment = { localOrigin, localEnd - localOrigin };

	return Intersects(localAABB, localSegment);
}


bool Intersects(const Segment& segment, const OBB& obb) {
	return Intersects(obb, segment);
}

bool Intersects(const OBB& obb, const Ray& ray) {
	Matrix4x4 InverseOBB = InverseOBBMatrix(obb);
	Vector3 localOrigin = TransformCoord(ray.origin, InverseOBB);
	Vector3 localEnd = TransformCoord(ray.origin + ray.diff, InverseOBB);
	AABB localAABB{ -obb.size,obb.size };

	Ray localRay = { localOrigin, localEnd - localOrigin };

	return Intersects(localAABB, localRay);
}


bool Intersects(const Ray& ray, const OBB& obb) {
	return Intersects(obb, ray);
}

bool Intersects(const OBB& obb, const Line& line) {
	Matrix4x4 InverseOBB = InverseOBBMatrix(obb);
	Vector3 localOrigin = TransformCoord(line.origin, InverseOBB);
	Vector3 localEnd = TransformCoord(line.origin + line.diff, InverseOBB);
	AABB localAABB{ -obb.size,obb.size };

	Line localLine = { localOrigin, localEnd - localOrigin };

	return Intersects(localAABB, localLine);
}


bool Intersects(const Line& line, const OBB& obb) {
	return Intersects(obb, line);
}

bool Intersects(const OBB& obbA, const OBB& obbB) {
	Vector3 axes[15];

	axes[0] = obbA.orientations[0];
	axes[1] = obbA.orientations[1];
	axes[2] = obbA.orientations[2];

	axes[3] = obbB.orientations[0];
	axes[4] = obbB.orientations[1];
	axes[5] = obbB.orientations[2];

	OBBVertex obbVertex[2];
	obbVertex[0].CreateOBBVertex(obbA);
	obbVertex[1].CreateOBBVertex(obbB);

	for (int i = 0; i < 6; i++) {

		Vector3 axis = Vector3Math::Normalize(axes[i]);

		float min[2] = { FLT_MAX,FLT_MAX };
		float max[2] = { -FLT_MAX,-FLT_MAX };

		for (int j = 0; j < 2; j++) {
			for (int k = 0; k < 8; k++) {
				float projection = Vector3Math::Dot(obbVertex[j].vertices[k], axis);

				min[j] = std::min(min[j], projection);
				max[j] = std::max(max[j], projection);
			}
		}

		float sumSpan = (max[0] - min[0]) + (max[1] - min[1]);
		float longSpan = std::max(max[0], max[1]) - std::min(min[0], min[1]);


		if (sumSpan < longSpan) {
			return false;
		}
	}

	// 外積9本
	int index = 6;

	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			axes[index] = Vector3Math::Cross(
				obbA.orientations[i],
				obbB.orientations[j]
			);
			index++;
		}
	}

	for (int i = 6; i < 15; i++) {
		if (Vector3Math::LengthSq(axes[i]) < 0.0000001f) {
			continue;
		}

		Vector3 axis = Vector3Math::Normalize(axes[i]);

		float min[2] = { FLT_MAX,FLT_MAX };
		float max[2] = { -FLT_MAX,-FLT_MAX };

		for (int j = 0; j < 2; j++) {
			for (int k = 0; k < 8; k++) {
				float projection = Vector3Math::Dot(obbVertex[j].vertices[k], axis);

				min[j] = std::min(min[j], projection);
				max[j] = std::max(max[j], projection);
			}
		}

		float sumSpan = (max[0] - min[0]) + (max[1] - min[1]);
		float longSpan = std::max(max[0], max[1]) - std::min(min[0], min[1]);


		if (sumSpan < longSpan) {
			return false;
		}
	}

	return true;
}


bool Intersects(const Capsule& capsule, const Plane& plane) {
	Vector3 start = capsule.segment.origin;
	Vector3 end = capsule.segment.origin + capsule.segment.diff;
	float d0 = Vector3Math::Dot(start, plane.normal) - plane.distance;
	float d1 = Vector3Math::Dot(end, plane.normal) - plane.distance;

	if (d0 * d1 <= 0.0f) {
		return true;
	}
	float minDistance = std::min(std::abs(d0), std::abs(d1));
	return minDistance <= capsule.radius;
}


bool Intersects(const Plane& plane, const Capsule& capsule) {
	return Intersects(capsule, plane);
}

} // namespace NemoEngine
