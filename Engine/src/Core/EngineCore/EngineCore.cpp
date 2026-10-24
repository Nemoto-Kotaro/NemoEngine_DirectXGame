#include "EngineCore.h"
#include <NemoEngine/Core/Logger/Logger.h>
#include <cassert>
#include "Core/Random/Random.h"

///=======================================
/// エンジン初期化
///=======================================

namespace NemoEngine {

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
	renderer_.Initialize(&graphicsDevice_, &shaderCompiler_, &assetsManager_, &clock_,resolution_, windowSize_, swapChain_.GetBufferCount());

	clock_.Initialize();
	clock_.SetTargetFPS(settings.targetFPS);
	std::random_device rd;
	RandomGenerator::SetSeed(rd());
	input_.Initialize(window_.GetHInstance(), window_.GetHWND());
	soundManager_.Initialize();


#ifdef USE_IMGUI
	imGuiManager_.Initialize(window_.GetHWND(), &graphicsDevice_, swapChain_.GetBufferCount());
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
		if (!swapChain_.IsReady()) {
			WaitMessage();
			continue;
		}
		BeginFrameImpl();

		sceneManager_.Update();


		sceneManager_.Draw();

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
