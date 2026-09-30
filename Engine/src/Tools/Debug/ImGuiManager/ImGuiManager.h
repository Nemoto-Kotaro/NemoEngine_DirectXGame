#pragma once
#ifdef USE_IMGUI

#include <Windows.h>
#include <d3d12.h>
#include <NemoEngine/Graphics/GraphicsComponent/GraphicsComponent.h>
#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_win32.h"
#include "externals/imgui/imgui_impl_dx12.h"

namespace NemoEngine {

class GraphicsDevice;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);



class ImGuiManager {
public:
	void Initialize(HWND hwnd,GraphicsDevice* graphicsDevice,uint32_t bufferCount);
	void Finalize();

	void BeginFrame();

private:
	WindowSize resolution_;
};




#endif // USE_IMGUI


} // namespace NemoEngine