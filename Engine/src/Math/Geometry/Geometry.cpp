#include <NemoEngine/Math/Geometry/Geometry.h>
#include <algorithm>


namespace NemoEngine {

float DistanceToPlane(const Vector3& point, const Plane& plane) {
	return Vector3Math::Dot(point, plane.normal) - plane.distance;
}


void OBBVertex::CreateOBBVertex(const OBB& obb) {
	Vector3 ex = obb.orientations[0] * obb.size.x;
	Vector3 ey = obb.orientations[1] * obb.size.y;
	Vector3 ez = obb.orientations[2] * obb.size.z;

	vertices[0] = obb.center - ex - ey - ez;
	vertices[1] = obb.center + ex - ey - ez;
	vertices[2] = obb.center - ex + ey - ez;
	vertices[3] = obb.center + ex + ey - ez;

	vertices[4] = obb.center - ex - ey + ez;
	vertices[5] = obb.center + ex - ey + ez;
	vertices[6] = obb.center - ex + ey + ez;
	vertices[7] = obb.center + ex + ey + ez;
}

Vector3 ClosestPoint(const Vector3& point, const Segment& segment) {
	Vector3 a = point - segment.origin;
	float len = Vector3Math::Length(segment.diff);
	float t = Vector3Math::Dot(a, segment.diff) / (len * len);
	t = std::clamp(t, 0.0f, 1.0f);

	return segment.origin + segment.diff * t;
}


Vector3 Perpendicular(const Vector3& vector) {
	if (vector.x != 0.0f || vector.y != 0.0f) {
		return { -vector.y ,vector.x ,0.0f };
	}

	return { 0.0f,-vector.z,vector.y };
}

Matrix4x4 InverseOBBMatrix(const OBB& o) {
	Matrix4x4 inv = {};

	// 軸（回転の逆 = 転置）
	for (int i = 0; i < 3; i++) {
		inv.m[0][i] = o.orientations[i].x;
		inv.m[1][i] = o.orientations[i].y;
		inv.m[2][i] = o.orientations[i].z;
	}

	inv.m[3][3] = 1.0f;

	// 位置（最後に）
	Vector3 t = o.center;

	inv.m[3][0] = -(t.x * inv.m[0][0] + t.y * inv.m[1][0] + t.z * inv.m[2][0]);
	inv.m[3][1] = -(t.x * inv.m[0][1] + t.y * inv.m[1][1] + t.z * inv.m[2][1]);
	inv.m[3][2] = -(t.x * inv.m[0][2] + t.y * inv.m[1][2] + t.z * inv.m[2][2]);

	return inv;
}

} // namespace NemoEngine