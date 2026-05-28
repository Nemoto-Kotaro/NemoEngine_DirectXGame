#pragma once
#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
namespace ImGuiUtility {
	ImVec2 ImGuiCurrentWindowSizeFromAspect(float aspect);

}
#endif // USE_IMGUI