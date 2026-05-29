#include "NemoEngine.h"
#include "Engine/EngineCore.h"

namespace NemoEngine {
	void Initialize(WindowSize resolution, WindowSize windowSize) { OriginalEngine::Initialize(resolution, windowSize); }
	void Finalize() { OriginalEngine::Finalize(); }
	bool ProcessMessage() { return OriginalEngine::ProcessMessage(); }
	void BeginFrame() { OriginalEngine::BeginFrame(); }
	void EndFrame() { OriginalEngine::EndFrame(); }


	Sound SoundLoad(const std::string& filename) { return OriginalEngine::Get()->GetSoundManger()->Load(filename); };
	void SoundPlay(const Sound& sound) { OriginalEngine::Get()->GetSoundManger()->Play(sound); };

	Texture TextureLoad(const std::string& filePath) { return OriginalEngine::Get()->GetAssetsManger()->GetTextureManager()->Load(filePath); };

	void SetLight(DirectionalLight& light) { OriginalEngine::Get()->GetRenderer()->SetLight(light); };
	void SetCamera(Camera* camera) { OriginalEngine::Get()->GetRenderer()->SetCamera(camera); };
	void SetPSOType(PSOType psoType) { OriginalEngine::Get()->GetRenderer()->SetPSOType(psoType); };


	void Draw(Model& model) { OriginalEngine::Get()->GetRenderer()->Submit(model); };
	void Draw(Sprite& sprite) { OriginalEngine::Get()->GetRenderer()->Submit(sprite); };

	void DrawTriangle(Transform& world, Vector4& color) {
		Texture texture = OriginalEngine::GetWhite1x1Texture();
		Transform2D uvTransform({ 1.0f, 1.0f }, 0.0f, { 0.0f, 0.0f });
		OriginalEngine::Get()->GetRenderer()->SubmitTriangle(world, color, texture, uvTransform);
	}

	void DrawTriangle(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
		color.w = 1.0f;//半透明非対応対応したらなくす
		OriginalEngine::Get()->GetRenderer()->SubmitTriangle(world, color, texture, uvTransform);
	}

	void DrawQuad(Transform& world, Vector4& color) {
		Texture texture = OriginalEngine::GetWhite1x1Texture();
		Transform2D uvTransform({ 1.0f, 1.0f }, 0.0f, { 0.0f, 0.0f });
		OriginalEngine::Get()->GetRenderer()->SubmitQuad(world, color, texture, uvTransform);
	}

	void DrawQuad(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
		color.w = 1.0f;//半透明非対応対応したらなくす
		OriginalEngine::Get()->GetRenderer()->SubmitQuad(world, color, texture, uvTransform);
	}

	void DrawSphere(Transform& world, Vector4& color) {
		Texture texture = OriginalEngine::GetWhite1x1Texture();
		Transform2D uvTransform({ 1.0f, 1.0f }, 0.0f, { 0.0f, 0.0f });
		OriginalEngine::Get()->GetRenderer()->SubmitSphere(world, color, texture, uvTransform);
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