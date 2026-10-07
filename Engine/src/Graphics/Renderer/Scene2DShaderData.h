#pragma once

#include <NemoEngine/Math/Math.h>

namespace NemoEngine {

struct Scene2DMaterialData {
	Vector4 color;
	Matrix4x4 uvTransform;
};

struct Scene2DTransformData {
	Matrix4x4 wvp;
};

} // namespace NemoEngine
