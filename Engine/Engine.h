#pragma once
#include "Engine/Core/Window/Window.h"
#include "Engine/Debug/DebugUtility/DebugUtility.h"
#include "GraphicsDevice.h"
#include "Engine/Graphics/DirectXCommon/DirectXCommon.h"
#include "Engine/Graphics/Renderer/Renderer.h"
#include "Engine/Input/Input.h"
#include "Engine/Audio/SoundManager/SoundManager.h"
#include "Engine/Graphics/TextureManager/TextureManager.h"
#include "Engine/Assets/Model/Model.h"
#include "Engine/Assets/Sprite/Sprite.h"


#ifdef USE_IMGUI
#include "Engine/Debug/ImGuiManager/ImGuiManager.h"
#endif // USE_IMGUI

class OriginalEngine final {
private:
	uint32_t clientWidth_ = 1280;
	uint32_t clientHeight_ = 720;

#ifdef _DEBUG
	D3DResourceLeakChecker leakCheck;
	Microsoft::WRL::ComPtr<ID3D12Debug1> debugController_ = nullptr;
#endif // _DEBUG

	Window window_;
	GraphicsDevice graphicsDevice_;
	DirectXCommon directXCommon_;
	Renderer renderer_;
	TextureManager textureManager_;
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
	static GraphicsDevice* GetGraphicsDevice() { return &Get().graphicsDevice_; };
	static uint32_t GetClientWidth() { return Get().clientWidth_; }
	static uint32_t GetClientHeight() { return Get().clientHeight_; }


	static void Initialize();
	static void Finalize();
	static void BeginFrame();
	static void EndFrame();
	static bool ProcessMessage();


	static Sound SoundLoad(const std::string& filename);
	static void SoundPlay(const Sound& sound);

	static void SetLight(DirectionalLight& light);
	static void Submit(Model& model, const Transform& transform);
	static void Submit(Sprite& sprite, const Transform2D& transform);

	static void BeginCamera(Camera& camera);
	static void EndCamera(Camera& camera);
	static void SetPSOType(PSOType psoType);

	static Texture TextureLoad(const std::string& filePath);

	static Input& GetInput() { return Get().input_; };

	//シングルトンにする
private:
	OriginalEngine() = default;
	~OriginalEngine() = default;
	OriginalEngine(const OriginalEngine&) = delete;
	OriginalEngine& operator=(const OriginalEngine&) = delete;
};

