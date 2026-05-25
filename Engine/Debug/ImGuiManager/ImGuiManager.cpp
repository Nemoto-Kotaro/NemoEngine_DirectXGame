#ifdef USE_IMGUI
#include "ImGuiManager.h"
#include "Engine/Graphics/GraphicsCommon/GraphicsCommon.h"
#include "externals/imgui/imgui_internal.h"
#include "Engine/Logger/Logger.h"


void ImGuiManager::Initialize(HWND hwnd, ImGuiInitDesc ctx,WindowSize resolution) {
	Logger::Log("ImGuiManager::Initialize START\n");

	resolution_ = resolution;

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGui_ImplWin32_Init(hwnd);
	uint32_t srvIndex = ctx.srvAllocator->Allocate();
	ImGui_ImplDX12_Init(ctx.device, ctx.bufferCount, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, ctx.srvAllocator->heap.Get(),
		GetCPUDescriptorHandle(ctx.srvAllocator, srvIndex),
		GetGPUDescriptorHandle(ctx.srvAllocator, srvIndex));
	ImGuiIO& io = ImGui::GetIO();
	io.Fonts->Build();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	Logger::Log("ImGuiManager::Initialize END\n");
}


void ImGuiManager::Finalize() {
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
}


void ImGuiManager::BeginFrame(WindowSize currentWindowSize) {
	//拡大に合わせる
	float scaleX = static_cast<float>(currentWindowSize.width) / static_cast<float>(resolution_.width);
	float scaleY = static_cast<float>(currentWindowSize.height) / static_cast<float>(resolution_.height);



	ImGui_ImplDX12_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
	ImGui::DockSpaceOverViewport(ImGui::GetMainViewport()->ID, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);
}


#endif // USE_IMGUI