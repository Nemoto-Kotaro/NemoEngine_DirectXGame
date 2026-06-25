#pragma once
#include "Engine/Math/Math.h"
#include <cstdint>

/// <summary>
/// 球
/// </summary>
struct Sphere {
	Vector3 center;
	float radius;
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


//カラーが混ざるが子の包括のためこう。
struct HierarchyData {
	Transform hierarchy;
	uint32_t color;
	HierarchyData* child;
};

//最近接点を求める
Vector3 ClosestPoint(const Vector3& point, const Segment& segment);

//垂直なベクトルを求める
Vector3 Perpendicular(const Vector3& vector);

//OOBの逆行列をつくる
Matrix4x4 InverseOBBMatrix(const OBB& o);