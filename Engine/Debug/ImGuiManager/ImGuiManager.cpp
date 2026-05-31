#ifdef USE_IMGUI
#include "ImGuiManager.h"
#include "Engine/Graphics/GraphicsComponent/GraphicsComponent.h"
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include "externals/imgui/imgui_internal.h"
#include "Engine/Logger/Logger.h"


void ImGuiManager::Initialize(HWND hwnd, GraphicsDevice* graphicsDevice, uint32_t bufferCount) {
	Logger::Log("ImGuiManager::SceneInitialize START\n");

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGui_ImplWin32_Init(hwnd);
	uint32_t srvIndex = graphicsDevice->GetSRVAllocator()->Allocate();
	ImGui_ImplDX12_Init(graphicsDevice->GetDevice(), bufferCount, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, graphicsDevice->GetSRVAllocator()->heap.Get(),
		graphicsDevice->GetSRVAllocator()->GetCPUDescriptorHandle(srvIndex),
		graphicsDevice->GetSRVAllocator()->GetGPUDescriptorHandle(srvIndex));
	ImGuiIO& io = ImGui::GetIO();
	io.Fonts->Build();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	Logger::Log("ImGuiManager::SceneInitialize END\n");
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


#endif // USE_IMGUI