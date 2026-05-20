#ifdef USE_IMGUI
#include "ImGuiManager.h"
#include "Engine/Graphics/GraphicsCommon/GraphicsCommon.h"
#include "externals/imgui/imgui_internal.h"


void ImGuiManager::Initialize(HWND hwnd, ImGuiInitDesc ctx, ID3D12GraphicsCommandList* commandList) {
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGui_ImplWin32_Init(hwnd);
	ImGui_ImplDX12_Init(ctx.device, ctx.bufferCount, ctx.rtvFormat, ctx.srvHeap,
		GetCPUDescriptorHandle(ctx.srvHeap, ctx.srvSize, 0),
		GetGPUDescriptorHandle(ctx.srvHeap, ctx.srvSize, 0));
	ImGuiIO& io = ImGui::GetIO();
	io.Fonts->Build();
	commandList_ = commandList;
}


void ImGuiManager::Finalize() {
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
}


void ImGuiManager::BeginFrame() {
	ImGui_ImplDX12_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
}


void ImGuiManager::EndFrame() {
	ImGui::Render();
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList_);



}



#endif // USE_IMGUI