#ifdef USE_IMGUI
#include "ImGuiManager.h"
#include "Graphics/GraphicsDevice/GraphicsDevice.h"
#include "externals/imgui/imgui_internal.h"
#include "externals/imgui/imnodes.h"
#include "externals/imgui/imnodes_internal.h"
#include <NemoEngine/Core/Logger/Logger.h>


namespace NemoEngine {

void ImGuiManager::Initialize(HWND hwnd, GraphicsDevice* graphicsDevice, uint32_t bufferCount) {
	Logger::Log("ImGuiManager::SceneInitialize START\n");

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImNodes::CreateContext();
	ImGui::StyleColorsDark();
	ImGui_ImplWin32_Init(hwnd);
	uint32_t srvIndex = graphicsDevice->GetSRVAllocator()->Allocate();
	if (srvIndex != DescriptorAllocator::kInvalidIndex) {
		ImGui_ImplDX12_Init(graphicsDevice->GetDevice(), bufferCount, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, graphicsDevice->GetSRVAllocator()->heap.Get(),
		graphicsDevice->GetSRVAllocator()->GetCPUDescriptorHandle(srvIndex),
		graphicsDevice->GetSRVAllocator()->GetGPUDescriptorHandle(srvIndex));
	}

	ImGuiIO& io = ImGui::GetIO();
	io.Fonts->AddFontFromFileTTF(
		"Resources/Fonts/NotoSansJP-Regular.ttf",
		16.0f,
		nullptr,
		io.Fonts->GetGlyphRangesJapanese()
	);
	io.Fonts->Build();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	Logger::Log("ImGuiManager::SceneInitialize END\n");
}


void ImGuiManager::Finalize() {
	if (ImGui::GetIO().BackendRendererUserData) {ImGui_ImplDX12_Shutdown();}
	ImGui_ImplWin32_Shutdown();
	ImNodes::DestroyContext();
	ImGui::DestroyContext();
}


void ImGuiManager::BeginFrame() {
	if (ImGui::GetIO().BackendRendererUserData) { ImGui_ImplDX12_NewFrame(); }
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
	ImGui::DockSpaceOverViewport(ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode, nullptr);
}



} // namespace NemoEngine
#endif // USE_IMGUI
