#pragma once
#ifdef USE_IMGUI

#include <Windows.h>
#include <d3d12.h>
#include "Engine/Graphics/GraphicsCommon/GraphicsCommon.h"
#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_win32.h"
#include "externals/imgui/imgui_impl_dx12.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);



class ImGuiManager {
public:
	void Initialize(HWND hwnd, ImGuiInitDesc ctx);
	void Finalize();

	void BeginFrame();
	void EndFrame(ID3D12GraphicsCommandList* commandList);

private:
};




#endif // USE_IMGUI
