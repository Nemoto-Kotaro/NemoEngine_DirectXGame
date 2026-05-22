#ifdef USE_IMGUI
#include "ImGuiManager.h"
#include "Engine/Graphics/GraphicsCommon/GraphicsCommon.h"
#include "externals/imgui/imgui_internal.h"
#include "Engine/Logger/Logger.h"


void ImGuiManager::Initialize(HWND hwnd, ImGuiInitDesc ctx) {
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGui_ImplWin32_Init(hwnd);
	uint32_t srvIndex = ctx.srvAllocator->Allocate();
	ImGui_ImplDX12_Init(ctx.device, ctx.bufferCount, ctx.rtvFormat, ctx.srvAllocator->heap.Get(),
		GetCPUDescriptorHandle(ctx.srvAllocator, srvIndex),
		GetGPUDescriptorHandle(ctx.srvAllocator, srvIndex));
	ImGuiIO& io = ImGui::GetIO();
	io.Fonts->Build();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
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
	ImGui::DockSpaceOverViewport(ImGui::GetMainViewport()->ID, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);
}


void ImGuiManager::EndFrame(ID3D12GraphicsCommandList* commandList) {
	Logger::Log(std::format("ImGui CommandList {:p}\n", static_cast<void*>(commandList)));
	ImGui::Render();
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList);
}



#endif // USE_IMGUI