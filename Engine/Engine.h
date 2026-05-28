#pragma once
#include "Engine/Core/Window/Window.h"
#include "Engine/Debug/DebugUtility/DebugUtility.h"
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Engine/Graphics/DirectXCommon/DirectXCommon.h"
#include "Engine/Graphics/Renderer/Renderer.h"
#include "Engine/Input/Input.h"
#include "Engine/Audio/SoundManager/SoundManager.h"
#include "Engine/Graphics/AssetsManager/AssetsManager.h"
#include "Engine/Assets/Model/Model.h"
#include "Engine/Assets/Sprite/Sprite.h"
#include "Engine/Core/TimeManager/TimeManager.h"
#include "Engine/Graphics/Camera/Camera.h"
#include "Engine/Assets/DirectionalLight/DirectionalLight.h"
#include "Engine/Debug/DebugCamera/DebugCamera.h"


#ifdef USE_IMGUI
#include "Engine/Debug/ImGuiManager/ImGuiManager.h"
#endif // USE_IMGUI

class OriginalEngine final {
private:
#ifdef _DEBUG
	D3DResourceLeakChecker leakCheck;
	Microsoft::WRL::ComPtr<ID3D12Debug1> debugController_ = nullptr;
#endif // _DEBUG

	//解像度
	WindowSize resolution_ = { 1920,1080 };

	//ウィンドウを最大化するか
	bool isFullWindow = false;

	//ウインドウ初期化時のサイズ
	const int32_t clientWidth_ = isFullWindow ? GetSystemMetrics(SM_CXSCREEN) : 1920;
	const int32_t clientHeight_ = isFullWindow ? GetSystemMetrics(SM_CYSCREEN) : 1080;

	WindowSize windowSize_ = { clientWidth_ ,clientHeight_ };


	Window window_;
	TimeManager timeManager_;
	GraphicsDevice graphicsDevice_;
	DirectXCommon directXCommon_;
	Renderer renderer_;
	AssetsManager assetsManager_;
	Input input_;
	SoundManager soundManager_;

#ifdef USE_IMGUI
	ImGuiManager imGuiManager_;
#endif // USE_IMGUI

	static OriginalEngine& Get() {
		static OriginalEngine instance;
		return instance;
	}

	void InitializeImpl();
	void FinalizeImpl();

	void BeginFrameImpl();
	void EndFrameImpl();

	bool ProcessMessageImpl();
public:


	static Renderer* GetRenderer() { return &Get().renderer_; };
	static AssetsManager* GetAssetsManger() { return &Get().assetsManager_; };
	static TimeManager* GetTimeManger() { return &Get().timeManager_; };
	static GraphicsDevice* GetGraphicsDevice() { return &Get().graphicsDevice_; };
	static uint32_t GetClientWidth() { return Get().resolution_.width; }
	static uint32_t GetClientHeight() { return Get().resolution_.height; }


	static void Initialize();
	static void Finalize();
	static void BeginFrame();
	static void EndFrame();
	static bool ProcessMessage();


	static Sound SoundLoad(const std::string& filename);
	static void SoundPlay(const Sound& sound);

	static void SetLight(DirectionalLight& light);
	static void Draw(Model& model);
	static void Draw(Sprite& sprite);
	static void DrawTriangle(Transform& world,Vector4& color, const Texture& texture = Get().GetWhite1x1Texture(), const Transform2D& uvTransform = Transform2D({ 1.0f,1.0f }, 0.0f, { 0.0f,0.0f }));
	static void DrawQuad(Transform& world, Vector4& color, const Texture& texture = Get().GetWhite1x1Texture(), const Transform2D& uvTransform = Transform2D({ 1.0f,1.0f }, 0.0f, { 0.0f,0.0f }));
	static void DrawSphere(Transform& world,Vector4& color, const Texture& texture = Get().GetWhite1x1Texture(), const Transform2D& uvTransform = Transform2D({ 1.0f,1.0f }, 0.0f, { 0.0f,0.0f }));

	static void SetCamera(Camera* camera);
	static void SetPSOType(PSOType psoType);

	static Texture TextureLoad(const std::string& filePath);
	static Texture GetWhite1x1Texture();

	static Input& GetInput() { return Get().input_; };

	//シングルトンにする
private:
	OriginalEngine() = default;
	~OriginalEngine() = default;
	OriginalEngine(const OriginalEngine&) = delete;
	OriginalEngine& operator=(const OriginalEngine&) = delete;
};

