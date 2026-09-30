#pragma once
#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#include <NemoEngine/Math/Math.h>
#include <NemoEngine/Assets/AssetsHandle/AssetsHandle.h>
#include <NemoEngine/Core/Utility/Easing/Easing.h>

namespace NemoEngine {

namespace ImGuiUtility {
	ImVec2 ImGuiCurrentWindowSizeFromAspect(float aspect);
	void EditTransform2D(Transform2D& transform, const char* text);
	void EditUVTransform2D(Transform2D& transform, const char* text);
	void EditTransform(Transform& transform,Vector3& editEuler, const char* text, float editSpeed = 0.05f);
	void EditMaterial(Material& material, const char* text);
	bool EditEasing(EaseSelect& easing, const char* text);
}

} // namespace NemoEngine
#endif // USE_IMGUI
