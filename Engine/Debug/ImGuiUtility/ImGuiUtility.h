#pragma once
#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#include "Engine/Math/Math.h"

namespace NemoEngine {

namespace ImGuiUtility {
	ImVec2 ImGuiCurrentWindowSizeFromAspect(float aspect);
	void EditTransform2D(Transform2D& transform, const char* text);
	void EditUVTransform2D(Transform2D& transform, const char* text);
	void EditTransform(Transform& transform,Vector3& editEuler, const char* text, float editSpeed = 0.05f);
}
#endif // USE_IMGUI

} // namespace NemoEngine