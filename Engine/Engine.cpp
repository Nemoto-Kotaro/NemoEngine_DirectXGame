#include "Engine.h"
#include "Engine/Logger/Logger.h"
#include <cassert>


void OriginalEngine::InitializeImpl(WindowSize resolution) {
	SetUnhandledExceptionFilter(ExportDump);
	resolution_ = resolution;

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
	renderer_.Initialize(&graphicsDevice_, &directXCommon_, &assetsManager_, resolution_, windowSize_);
	input_.Initialize(window_.GetHInstance(), window_.GetHWND());
	soundManager_.Initialize();

#ifdef USE_IMGUI
	imGuiManager_.Initialize(window_.GetHWND(), &graphicsDevice_, directXCommon_.GetBufferCount());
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
	renderer_.Render(directXCommon_.GetCurrentFrame(), directXCommon_.GetViewport(), directXCommon_.GetScissorRect(), directXCommon_.GetDSVHandle());


	//これは最後にやる
	directXCommon_.EndFrame();
}


bool OriginalEngine::ProcessMessageImpl() {
	return window_.ProcessMessage();
}

///============================
/// 関数の呼び出し定義
///============================


void OriginalEngine::Initialize(WindowSize resolution) { Get()->InitializeImpl(resolution); };
void OriginalEngine::Finalize() { Get()->FinalizeImpl(); };
void OriginalEngine::BeginFrame() { Get()->BeginFrameImpl(); };
void OriginalEngine::EndFrame() { Get()->EndFrameImpl(); };
bool OriginalEngine::ProcessMessage() { return Get()->ProcessMessageImpl(); };
Texture OriginalEngine::GetWhite1x1Texture() { return Get()->renderer_.GetWhite1x1Texture(); };


namespace NemoEngine {
	Sound SoundLoad(const std::string& filename) { return OriginalEngine::Get()->GetSoundManger()->Load(filename); };
	void SoundPlay(const Sound& sound) { OriginalEngine::Get()->GetSoundManger()->Play(sound); };

	Texture TextureLoad(const std::string& filePath) { return OriginalEngine::Get()->GetAssetsManger()->GetTextureManager()->Load(filePath); };

	void SetLight(DirectionalLight& light) { OriginalEngine::Get()->GetRenderer()->SetLight(light); };
	void SetCamera(Camera* camera) { OriginalEngine::Get()->GetRenderer()->SetCamera(camera); };
	void SetPSOType(PSOType psoType) { OriginalEngine::Get()->GetRenderer()->SetPSOType(psoType); };


	void Draw(Model& model) { OriginalEngine::Get()->GetRenderer()->Submit(model); };
	void Draw(Sprite& sprite) { OriginalEngine::Get()->GetRenderer()->Submit(sprite); };

	void DrawTriangle(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
		color.w = 1.0f;//半透明非対応対応したらなくす
		OriginalEngine::Get()->GetRenderer()->SubmitTriangle(world, color, texture, uvTransform);
	}

	void DrawQuad(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
		color.w = 1.0f;//半透明非対応対応したらなくす
		OriginalEngine::Get()->GetRenderer()->SubmitQuad(world, color, texture, uvTransform);
	}

	void DrawSphere(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
		color.w = 1.0f;//半透明非対応対応したらなくす
		OriginalEngine::Get()->GetRenderer()->SubmitSphere(world, color, texture, uvTransform);
	}


	float GetDeltaTime() { return OriginalEngine::Get()->GetTimeManger()->GetDeltaTime(); };
	float GetTotalTime() { return OriginalEngine::Get()->GetTimeManger()->GetTotalTime(); };
	float GetFPS() { return OriginalEngine::Get()->GetTimeManger()->GetFPS(); };



	bool IsKeyPress(uint8_t keyNumber) { return OriginalEngine::Get()->GetInput()->IsKeyPress(keyNumber); };
	bool IsKeyNone(uint8_t keyNumber) { return OriginalEngine::Get()->GetInput()->IsKeyNone(keyNumber); };
	bool IsKeyTrigger(uint8_t keyNumber) { return OriginalEngine::Get()->GetInput()->IsKeyTrigger(keyNumber); };
	bool IsKeyRelease(uint8_t keyNumber) { return OriginalEngine::Get()->GetInput()->IsKeyRelease(keyNumber); };

	bool IsComboTrigger(uint8_t key1, uint8_t key2) { return OriginalEngine::Get()->GetInput()->IsComboTrigger(key1, key2); };

	bool IsMousePress(MouseButton button) { return OriginalEngine::Get()->GetInput()->IsMousePress(button); };
	bool IsMouseNone(MouseButton button) { return OriginalEngine::Get()->GetInput()->IsMouseNone(button); };
	bool IsMouseTrigger(MouseButton button) { return OriginalEngine::Get()->GetInput()->IsMouseTrigger(button); };
	bool IsMouseRelease(MouseButton button) { return OriginalEngine::Get()->GetInput()->IsMouseRelease(button); };

	Vector2 GetMousePoint() { return OriginalEngine::Get()->GetInput()->GetMousePoint(); };
	Vector2 GetMouseMovement() { return OriginalEngine::Get()->GetInput()->GetMouseMovement(); };

	float GetMouseScroll() { return OriginalEngine::Get()->GetInput()->GetMouseScroll(); };
}