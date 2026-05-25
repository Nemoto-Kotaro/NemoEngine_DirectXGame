#include "ImGuiUtility.h"


ImVec2 ImGuiCrrentWindowSizeFromAspect(float aspect) {
    ImVec2 avail = ImGui::GetContentRegionAvail();
    ImVec2 size;

    float availAspect = avail.x / avail.y;

    if (availAspect > aspect) {
        // 横が余る → 縦基準
        size.y = avail.y;
        size.x = avail.y * aspect;
    } else {
        // 縦が余る → 横基準
        size.x = avail.x;
        size.y = avail.x / aspect;
    }

    return size;
}