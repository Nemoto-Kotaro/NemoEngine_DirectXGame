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
	timeManager_.Initialize();
	assetsManager_.Initialize(&graphicsDevice_, &directXCommon_);
	renderer_.Initialize(&graphicsDevice_, &directXCommon_, &assetsManager_, resolution_,windowSize_);
	input_.Initialize(window_.GetHInstance(), window_.GetHWND());
	soundManager_.Initialize();

#ifdef USE_IMGUI
	imGuiManager_.Initialize(window_.GetHWND(), &graphicsDevice_,directXCommon_.GetBufferCount());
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
	input_.Update();
	timeManager_.Update();

	soundManager_.Update();
	directXCommon_.BeginFrame();

#ifdef USE_IMGUI
	imGuiManager_.BeginFrame();
#endif // USE_IMGUI


	renderer_.BeginFrame(directXCommon_.GetFrameCommandList());




#ifdef USE_IMGUI
	timeManager_.ImGuiDebugDraw();
#endif // USE_IMGUI

}


void OriginalEngine::EndFrameImpl() {
	input_.EndFrame();
	renderer_.Render(directXCommon_.GetCurrentFrame(), directXCommon_.GetViewport(), directXCommon_.GetScissorRect(),directXCommon_.GetDSVHandle());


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

Texture OriginalEngine::TextureLoad(const std::string& filePath) { return Get().assetsManager_.GetTextureManager()->Load(filePath); };
Texture OriginalEngine::GetWhite1x1Texture() { return Get().renderer_.GetWhite1x1Texture(); };

void OriginalEngine::SetLight(DirectionalLight& light) { Get().renderer_.SetLight(light); };
void OriginalEngine::Draw(Model& model) { Get().renderer_.Submit(model); };
void OriginalEngine::Draw(Sprite& sprite) { Get().renderer_.Submit(sprite); };

void OriginalEngine::DrawTriangle(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
	color.w = 1.0f;//半透明非対応対応したらなくす
	Get().renderer_.SubmitTriangle(world,color,texture,uvTransform);
}

void OriginalEngine::DrawQuad(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
	color.w = 1.0f;//半透明非対応対応したらなくす
	Get().renderer_.SubmitQuad(world, color, texture, uvTransform);
}

void OriginalEngine::DrawSphere(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
	color.w = 1.0f;//半透明非対応対応したらなくす
	Get().renderer_.SubmitSphere(world, color, texture, uvTransform);
}

void OriginalEngine::SetCamera(Camera* camera) { Get().renderer_.SetCamera(camera); };
void OriginalEngine::SetPSOType(PSOType psoType) { Get().renderer_.SetPSOType(psoType); };
