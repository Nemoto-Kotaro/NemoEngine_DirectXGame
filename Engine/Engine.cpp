#include "Engine.h"
#include "Engine/Logger/Logger.h"
#include <cassert>


void OriginalEngine::InitializeImpl() {
	SetUnhandledExceptionFilter(ExportDump);
	//COMの初期化
	HRESULT hr = CoInitializeEx(0, COINIT_MULTITHREADED);
	assert(SUCCEEDED(hr));

	Logger::Initialize();
	window.Initialize(clientWidth_, clientHeight_);

#ifdef _DEBUG

	if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController_)))) {
		//デバックレイヤーを有効化する
		debugController_->EnableDebugLayer();
		//さらにGPU側でもチェックを行うようにする
		debugController_->SetEnableGPUBasedValidation(TRUE);
	}

#endif // _DEBUG


	directXCommon.Initialize(window.GetHWND(), clientWidth_, clientHeight_);
	textureManager_.Initialize(directXCommon.GetSRVHeap(), directXCommon.GetDescriptorSize().srv);
	renderer_.Initialize(directXCommon.GetDevice(), directXCommon.GetGraphicsCommandContext(), directXCommon.GetShaderCompilerContext(), &textureManager_);
	input_.Initialize(window.GetHInstance(), window.GetHWND());
	soundManager_.Initialize();

#ifdef USE_IMGUI
	imGuiManager_.Initialize(window.GetHWND(), directXCommon.GetImGuiInitDesc(), directXCommon.GetCommandList());
#endif // USE_IMGUI

}


void OriginalEngine::FinalizeImpl() {
	directXCommon.WaitForGPU();
#ifdef USE_IMGUI
	imGuiManager_.Finalize();
#endif // USE_IMGUI
	soundManager_.Finalize();
	directXCommon.Finalize();
	window.Finalize();
	//Comの終了処理
	CoUninitialize();

}

void OriginalEngine::BeginFrameImpl() {
	directXCommon.BeginFrame();
	input_.Update();
	soundManager_.Update();
	renderer_.BeginFrame();

#ifdef USE_IMGUI
	imGuiManager_.BeginFrame();
#endif // USE_IMGUI

}


void OriginalEngine::EndFrameImpl() {
	renderer_.Flush(directXCommon.GetSwapChain()->GetCurrentBackBufferIndex());

#ifdef USE_IMGUI
	imGuiManager_.EndFrame();
#endif // USE_IMGUI

	//これは最後にやる
	directXCommon.EndFrame();
}


bool OriginalEngine::ProcessMessageImpl() {
	return window.ProcessMessage();
}

///============================
/// 関数の呼び出し定義
///============================
/// 
void OriginalEngine::Initialize() { Get().InitializeImpl(); };
void OriginalEngine::Finalize() { Get().FinalizeImpl(); };
void OriginalEngine::BeginFrame() { Get().BeginFrameImpl(); };
void OriginalEngine::EndFrame() { Get().EndFrameImpl(); };
bool OriginalEngine::ProcessMessage() { return Get().ProcessMessageImpl(); };


Sound OriginalEngine::SoundLoad(const std::string& filename) { return Get().soundManager_.Load(filename); };
void OriginalEngine::SoundPlay(const Sound& sound) { Get().soundManager_.Play(sound); };

Texture OriginalEngine::TextureLoad(const std::string& filePath) { return Get().textureManager_.Load(filePath); };

void OriginalEngine::SetLight(DirectionalLight& light) { Get().renderer_.SetLight(light); };
void OriginalEngine::Submit(Model& model, const Transform& transform) { Get().renderer_.Submit(model, transform); };
void OriginalEngine::Submit(Sprite& sprite, const Transform2D & transform) { Get().renderer_.Submit(sprite, transform); };
void OriginalEngine::BeginCamera(Camera& camera) { Get().renderer_.BeginCamera(camera); };
void OriginalEngine::EndCamera(Camera& camera) { Get().renderer_.EndCamera(camera); };
void OriginalEngine::SetPSOType(PSOType psoType) { Get().renderer_.SetPSOType(psoType); };
