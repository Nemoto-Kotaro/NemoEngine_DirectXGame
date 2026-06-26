#pragma once
#include "Engine/Math/Transform/Transform.h"

class Hierarchy {
	Hierarchy* parentNode = nullptr; // 親のHierarchy（親にさらに親がいるなら）
	Transform* parentTransform = nullptr; // 直近の親のTransform（親がいれば必ず入る）

	Hierarchy(Transform* requiredParent, Hierarchy* optionalParentNode = nullptr);
	Transform EvaluateParentTransform();
};

