#pragma once
#include <NemoEngine/Math/Vector/Vector.h>
#include <NemoEngine/Math/Matrix/Matrix.h>
#include <cstdint>

/// <summary>
/// 球
/// </summary>
namespace NemoEngine {

struct Sphere {
	Vector3 center;
	float radius;
};

// Y軸固定の円柱。回転を扱う必要が出るまでは、だるまのコマや円形攻撃範囲に使用する。
struct Cylinder {
	Vector3 center;
	float radius;
	float halfHeight;
};

// Y軸固定の輪状範囲。地面を走る衝撃波など、内側を通過済みにしたい攻撃に使用する。
struct Ring {
	Vector3 center;
	float innerRadius;
	float outerRadius;
	float halfHeight;
};

struct Line {
	Vector3 origin;//!<始点
	Vector3 diff;//!<終点への差分ベクトル
};

struct Ray {
	Vector3 origin;//!<始点
	Vector3 diff;//!<終点への差分ベクトル
};

struct Segment {
	Vector3 origin;//!<始点
	Vector3 diff;//!<終点への差分ベクトル
};

struct Plane {
	Vector3 normal;//!<法線
	float distance;//<!距離
};

float DistanceToPlane(const Vector3& point, const Plane& plane);

struct Triangle {
	Vector3 vertices[3];//<!3頂点
};

struct AABB {
	Vector3 min;//<!最小点
	Vector3 max;//<!最大点
};


struct OBB {
	Vector3 center;
	Vector3 orientations[3];
	Vector3 size;
};

struct OBBVertex {
	Vector3 vertices[8];
	void CreateOBBVertex(const OBB& obb);
};

struct Capsule {
	Segment segment;
	float radius;
};



//最近接点を求める
Vector3 ClosestPoint(const Vector3& point, const Segment& segment);

//垂直なベクトルを求める
Vector3 Perpendicular(const Vector3& vector);

//OOBの逆行列をつくる
Matrix4x4 InverseOBBMatrix(const OBB& o);

} // namespace NemoEngine
