#pragma once
#include "Engine/Core/Window/Window.h"
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Engine/Graphics/DirectXCommon/DirectXCommon.h"
#include "Engine/Graphics/Renderer/Renderer.h"
#include "Engine/Input/Input.h"
#include "Engine/Audio/SoundManager/SoundManager.h"
#include "Engine/Graphics/AssetsManager/AssetsManager.h"
#include "Engine/Assets/Model/Model.h"
#include "Engine/Assets/Sprite/Sprite.h"
#include "Engine/Core/Clock/Clock.h"
#include "Engine/Graphics/Camera/Camera.h"
#include "Engine/Graphics/Lighting/DirectionalLight/DirectionalLight.h"
#include "Engine/Debug/DebugCamera/DebugCamera.h"
#include "Engine/Math/Math.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Core/Scene/SceneManager/SceneManager.h"
#include "Engine/Debug/DebugUtility/DebugUtility.h"

#ifdef USE_IMGUI
#include "Engine/Debug/ImGuiManager/ImGuiManager.h"
#include "Engine/Debug/ImGuiUtility/ImGuiUtility.h"
#endif // USE_IMGUI

class EngineCore final {
private:
	//シングルトンにする
	EngineCore() = default;
	~EngineCore() = default;
	EngineCore(const EngineCore&) = delete;
	EngineCore& operator=(const EngineCore&) = delete;
private:
#ifdef _DEBUG
	D3DResourceLeakChecker leakCheck;
	Microsoft::WRL::ComPtr<ID3D12Debug1> debugController_ = nullptr;
#endif // _DEBUG

	//解像度
	WindowSize resolution_ = { 1920,1080 };

	//ウィンドウを最大化するか(ウィンドウバーのせいか最大化は表示ちょいおかしい)
	bool isFullWindow = false;

	//ウインドウ初期化時のサイズ

	WindowSize windowSize_ = isFullWindow ? WindowSize(GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)) : WindowSize(1920, 1080);


	Window window_;
	Clock clock_;
	GraphicsDevice graphicsDevice_;
	DirectXCommon directXCommon_;
	Renderer renderer_;
	AssetsManager assetsManager_;
	Input input_;
	SoundManager soundManager_;

	SceneManager sceneManager_;

#ifdef USE_IMGUI
	ImGuiManager imGuiManager_;
#endif // USE_IMGUI


	void InitializeImpl(WindowSize resolution, WindowSize windowSize);
	void FinalizeImpl();
	void RanImpl();

	void BeginFrameImpl();
	void EndFrameImpl();

	bool ProcessMessageImpl();
public:

	static EngineCore* Get() {
		static EngineCore instance;
		return &instance;
	}


	static Renderer* GetRenderer() { return &Get()->renderer_; };
	static AssetsManager* GetAssetsManger() { return &Get()->assetsManager_; };
	static SoundManager* GetSoundManger() { return &Get()->soundManager_; };
	static Clock* GetTimeManger() { return &Get()->clock_; };
	static Input* GetInput() { return &Get()->input_; };
	static GraphicsDevice* GetGraphicsDevice() { return &Get()->graphicsDevice_; };
	static Vector2 GetResolution() { return  { static_cast<float>(Get()->resolution_.width),static_cast<float>(Get()->resolution_.height) }; };
	static SceneManager* GetSceneManager() { return &Get()->sceneManager_; };

	static void Initialize(WindowSize resolution, WindowSize windowSize);
	static void Ran();
	static void Finalize();


	static Texture GetWhite1x1Texture();
};


