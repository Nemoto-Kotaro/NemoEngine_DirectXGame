#pragma once
#include <NemoEngine/Math/Transform/Transform.h>

namespace NemoEngine {

struct Hierarchy{
	Hierarchy* parentNode = nullptr; // 親のHierarchy（親にさらに親がいるなら）
	Transform* parentTransform = nullptr; // 直近の親のTransform（親がいれば必ず入る）

	void Initialize(Transform* requiredParent, Hierarchy* optionalParentNode = nullptr);
	Transform EvaluateParentTransform();
};



} // namespace NemoEngine