#pragma once
#include "Engine/Core/Window/Window.h"
#include "Engine/Graphics/GraphicsDevice/GraphicsDevice.h"
#include "Engine/Graphics/SwapChain/SwapChain.h"
#include "Engine/Graphics/Upload/UploadContext.h"
#include "Engine/Graphics/Shader/ShaderCompiler.h"
#include "Engine/Graphics/Renderer/Renderer.h"
#include "Engine/Input/Input.h"
#include "Engine/Audio/SoundManager/SoundManager.h"
#include "Engine/Graphics/AssetsManager/AssetsManager.h"
#include "Engine/Assets/Sprite/Sprite.h"
#include "Engine/Core/Clock/Clock.h"
#include "Engine/Math/Math.h"
#include "Engine/Core/Scene/SceneManager/SceneManager.h"
#include "Engine/Debug/DebugUtility/DebugUtility.h"
#include "Engine/AI/AISystem.h"

#ifdef USE_IMGUI
#include "Engine/Debug/ImGuiManager/ImGuiManager.h"
#endif // USE_IMGUI

namespace NemoEngine {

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

	// ウインドウ初期化時の実サイズ
	WindowSize windowSize_ = { 1920, 1080 };


	Window window_;
	Clock clock_;
	GraphicsDevice graphicsDevice_;
	SwapChain swapChain_;
	UploadContext uploadContext_;
	ShaderCompiler shaderCompiler_;
	Renderer renderer_;
	AssetsManager assetsManager_;
	Input input_;
	SoundManager soundManager_;

	AISystem aiSystem_;

	SceneManager sceneManager_;
	bool isExitRequested_ = false;

#ifdef USE_IMGUI
	ImGuiManager imGuiManager_;
#endif // USE_IMGUI


	void InitializeImpl(const EngineSettings& settings);
	void FinalizeImpl();
	void RanImpl();

	void BeginFrameImpl();
	void EndFrameImpl();

	bool ProcessMessageImpl();
public:

	//ゲットインスタンス省略ゆるしてね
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
	static AISystem* GetAISystem() { return &Get()->aiSystem_; };

	static void Initialize(const EngineSettings& settings);
	static void Ran();
	static void Finalize();
	static void RequestExit() { Get()->isExitRequested_ = true; }


	static Texture GetWhite1x1Texture();
};




} // namespace NemoEngine
