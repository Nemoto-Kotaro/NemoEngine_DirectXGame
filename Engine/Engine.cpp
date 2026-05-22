#include "Engine.h"
#include "Engine/Logger/Logger.h"
#include <cassert>


void OriginalEngine::InitializeImpl() {
	SetUnhandledExceptionFilter(ExportDump);
	//COMの初期化
	HRESULT hr = CoInitializeEx(0, COINIT_MULTITHREADED);
	assert(SUCCEEDED(hr));

	Logger::Initialize();
	window_.Initialize(clientWidth_, clientHeight_);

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
	directXCommon_.Initialize(window_.GetHWND(), clientWidth_, clientHeight_, &graphicsDevice_);
	textureManager_.Initialize(&graphicsDevice_, directXCommon_.GetUploadCommand());
	renderer_.Initialize(&graphicsDevice_, &directXCommon_, &textureManager_);
	input_.Initialize(window_.GetHInstance(), window_.GetHWND());
	soundManager_.Initialize();

#ifdef USE_IMGUI
	imGuiManager_.Initialize(window_.GetHWND(), directXCommon_.GetImGuiInitDesc());
#endif // USE_IMGUI

}


void OriginalEngine::FinalizeImpl() {
	graphicsDevice_.Flush();
#ifdef USE_IMGUI
	imGuiManager_.Finalize();
#endif // USE_IMGUI
	soundManager_.Finalize();
	directXCommon_.Finalize();
	graphicsDevice_.Finalize();
	window_.Finalize();
	//Comの終了処理
	CoUninitialize();

}

void OriginalEngine::BeginFrameImpl() {
	directXCommon_.BeginFrame();
	input_.Update();
	soundManager_.Update();

#ifdef USE_IMGUI
	imGuiManager_.BeginFrame();
#endif // USE_IMGUI


	renderer_.BeginFrame();
}


void OriginalEngine::EndFrameImpl() {
	renderer_.Flush(directXCommon_.GetSwapChain()->GetCurrentBackBufferIndex(),directXCommon_.GetFrameCommandList());

#ifdef USE_IMGUI
	imGuiManager_.EndFrame(directXCommon_.GetFrameCommandList());
#endif // USE_IMGUI

	//これは最後にやる
	directXCommon_.EndFrame();
}


bool OriginalEngine::ProcessMessageImpl() {
	return window_.ProcessMessage();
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
