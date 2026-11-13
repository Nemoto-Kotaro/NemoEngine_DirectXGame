#include "EngineCore.h"
#include <NemoEngine/Core/Logger/Logger.h>
#include <cassert>
#include "Core/Random/Random.h"

#ifdef USE_IMGUI
#include <NemoEngine/NemoEngine.h>
#include <fstream>
#include <json.hpp>
#endif

///=======================================
/// エンジン初期化
///=======================================

namespace NemoEngine {

#ifdef USE_IMGUI
namespace {
	constexpr wchar_t kEngineUserStatePath[] = L"EngineUserState.json";
	constexpr wchar_t kEngineUserStateTempPath[] = L"EngineUserState.json.tmp";
}
#endif

void EngineCore::InitializeImpl(const EngineSettings& settings) {
	SetUnhandledExceptionFilter(ExportDump);
	isExitRequested_ = false;
	resolution_ = settings.resolution;
	windowSize_ = settings.windowSize;
	if (settings.isFullscreen) {
		windowSize_ = { GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) };
	}

	//COMの初期化
	HRESULT hr = CoInitializeEx(0, COINIT_MULTITHREADED);
	assert(SUCCEEDED(hr));

	Logger::Initialize();
	window_.Initialize(windowSize_.width, windowSize_.height, settings.isFullscreen, settings.windowTitle);
	const WindowSize clientSize = window_.GetClientSize();
	if (clientSize.width > 0 && clientSize.height > 0) {
		windowSize_ = clientSize;
	}

	//===========デバックレイヤ有効化===========
#ifdef _DEBUG

	if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController_)))) {
		//デバックレイヤーを有効化する
		debugController_->EnableDebugLayer();
		//さらにGPU側でもチェックを行うようにする
		debugController_->SetEnableGPUBasedValidation(TRUE);
	}

#endif // _DEBUG

	graphicsDevice_.Initialize();
	uploadContext_.Initialize(&graphicsDevice_);
	swapChain_.Initialize(window_.GetHWND(), windowSize_, &graphicsDevice_, settings.vSync, settings.swapChainBufferCount);
	shaderCompiler_.Initialize();

	assetsManager_.Initialize(&graphicsDevice_, &uploadContext_);
	renderer_.Initialize(&graphicsDevice_, &shaderCompiler_, &assetsManager_, &clock_, resolution_, swapChain_.GetBufferCount());

	clock_.Initialize();
	clock_.SetTargetFPS(settings.targetFPS);
	std::random_device rd;
	RandomGenerator::SetSeed(rd());
	input_.Initialize(window_.GetHInstance(), window_.GetHWND());
	soundManager_.Initialize();


#ifdef USE_IMGUI
	imGuiManager_.Initialize(window_.GetHWND(), &graphicsDevice_, swapChain_.GetBufferCount());
	isGridVisible_ = false;
	std::ifstream input(kEngineUserStatePath);
	const auto saved = nlohmann::json::parse(input, nullptr, false);
	const auto grid = saved.find("showGrid");
	if (grid != saved.end() && grid->is_boolean()) {
		isGridVisible_ = grid->get<bool>();
	}

	const auto editor = saved.find("particleEditorOpen");
	if (editor != saved.end() && editor->is_boolean() && editor->get<bool>()) {
		particleEffectEditor_.Open(false);
	}
#endif // USE_IMGUI

}


///=======================================
/// フレーム開始処理
///=======================================


void EngineCore::BeginFrameImpl() {
	// GPUのフレームコンテキストを取得する前に待機する。
	clock_.BeginFrame();
	input_.Update();
	swapChain_.BeginFrame();

	soundManager_.Update();

#ifdef USE_IMGUI
	imGuiManager_.BeginFrame();
	clock_.ImGuiDebugDraw();
#endif // USE_IMGUI


	renderer_.BeginFrame(swapChain_.GetFrameCommandList());

}


///=======================================
/// ゲームループ部分
///=======================================

void EngineCore::RanImpl() {
	while (!isExitRequested_ && window_.ProcessMessage()) {
		const WindowSize clientSize = window_.GetClientSize();
		if (clientSize.width <= 0 || clientSize.height <= 0 || !swapChain_.IsReady()) {
			WaitMessage();
			continue;
		}

		if (!swapChain_.Resize(clientSize)) {
			break;
		}

		BeginFrameImpl();

		sceneManager_.Update();


		sceneManager_.Draw();

#ifdef USE_IMGUI
		if (ImGui::BeginMainMenuBar()) {
			if (ImGui::BeginMenu("Tool")) {
				if (ImGui::MenuItem("Particle Editor")) {
					particleEffectEditor_.Open();
				}

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("View")) {
				ImGui::MenuItem("Grid", nullptr, &isGridVisible_);
				ImGui::EndMenu();
			}

			ImGui::EndMainMenuBar();
		}

		particleEffectEditor_.Update(clock_.GetDeltaTime());
		particleEffectEditor_.Draw();
		if (isGridVisible_) {
			DrawGrid();
		}
#endif

		EndFrameImpl();

	}
}



///=======================================
/// 描画とフレーム終了処理
///=======================================

void EngineCore::EndFrameImpl() {
	aiSystem_.Update();
	Logger::ImGuiLogPush();

	input_.EndFrame();
	renderer_.Render(swapChain_.GetCurrentFrame(), swapChain_.GetViewport(), swapChain_.GetScissorRect(), swapChain_.GetDSVHandle());


	//これは最後にやる
	swapChain_.EndFrame();
}


///=======================================
/// エンジン終了処理
///=======================================

void EngineCore::FinalizeImpl() {
	graphicsDevice_.Flush();
#ifdef USE_IMGUI
	const nlohmann::json saved = {
		{ "showGrid", isGridVisible_ },
		{ "particleEditorOpen", particleEffectEditor_.IsOpen() }
	};
	std::ofstream output(kEngineUserStateTempPath, std::ios::binary | std::ios::trunc);
	output << saved.dump(2) << '\n';
	output.close();
	if (!output || !MoveFileExW(kEngineUserStateTempPath, kEngineUserStatePath, MOVEFILE_REPLACE_EXISTING)) {
		Logger::Log("Failed to save EngineUserState.json\n");
	}

	imGuiManager_.Finalize();
#endif // USE_IMGUI
	soundManager_.Finalize();
	renderer_.Finalize();
	assetsManager_.Finalize();
	swapChain_.Finalize();
	uploadContext_.Finalize();
	shaderCompiler_.Finalize();
	graphicsDevice_.Finalize();
	window_.Finalize();
	//Comの終了処理
	CoUninitialize();

}


///=======================================
/// エンジン終了処理
///=======================================



bool EngineCore::ProcessMessageImpl() {
	return window_.ProcessMessage();
}

///============================
/// 関数の呼び出し定義
///============================


void EngineCore::Initialize(const EngineSettings& settings) { Get()->InitializeImpl(settings); };
void EngineCore::Ran() { Get()->RanImpl(); };
void EngineCore::Finalize() { Get()->FinalizeImpl(); };
Texture EngineCore::GetWhite1x1Texture() { return Get()->assetsManager_.GetTextureLoader()->GetWhite1x1Texture(); };



} // namespace NemoEngine
