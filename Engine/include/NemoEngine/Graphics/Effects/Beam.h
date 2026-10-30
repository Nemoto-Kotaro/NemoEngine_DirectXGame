#pragma once
#include <NemoEngine/Math/Vector/Vector.h>

namespace NemoEngine {

struct Beam {
	Vector3 start{};
	Vector3 end{ 0.0f, 0.0f, 1.0f };
	float width = 0.6f;
	Vector4 color{ 0.1f, 0.6f, 1.0f, 1.0f };
	float intensity = 1.5f;
	float scrollSpeed = 2.0f;
};

} // namespace NemoEngine
