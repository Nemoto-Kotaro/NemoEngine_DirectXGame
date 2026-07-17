#include "NemoEngine.h"
#include "Engine/EngineCore.h"
#include "Engine/Core/Random/Random.h"

namespace NemoEngine {
	void Initialize(WindowSize resolution, WindowSize windowSize) { EngineCore::Initialize(resolution, windowSize); }
	void Ran() { EngineCore::Ran(); };
	void Finalize() { EngineCore::Finalize(); }


	void ChangeScene(std::unique_ptr<BaseScene> scene) { EngineCore::GetSceneManager()->ChangeScene(std::move(scene)); };

	Sound SoundLoad(const std::string& filename) { return EngineCore::Get()->GetSoundManger()->Load(filename); };
	void SoundPlay(const Sound& sound) { EngineCore::Get()->GetSoundManger()->Play(sound); };

	Texture TextureLoad(const std::string& filePath) { return EngineCore::Get()->GetAssetsManger()->GetTextureLoader()->Load(filePath); };
	Model ModelLoad(const std::string& filePath) { return EngineCore::Get()->GetAssetsManger()->LoadModel(filePath); };
	Texture GetWhiteTexture1x1() { return EngineCore::Get()->GetAssetsManger()->GetTextureLoader()->GetWhite1x1Texture(); };

	void SetLight(DirectionalLight& light) { EngineCore::Get()->GetRenderer()->SetLight(light); };
	void SetCamera(Camera* camera) { EngineCore::Get()->GetRenderer()->SetCamera(camera); };


	void DrawModel(Model& model, const Transform& transform) { EngineCore::Get()->GetRenderer()->Submit(model, transform); };
	void DrawModel(Model& model, const Matrix4x4& world, RenderDimension dimension) { EngineCore::Get()->GetRenderer()->Submit(model, world, dimension); };
	void DrawModel2D(Model& model, Transform& transform) { EngineCore::Get()->GetRenderer()->Submit2D(model, transform); };
	void DrawSprite(Sprite& sprite, const Transform2D& transform) { EngineCore::Get()->GetRenderer()->Submit(sprite, transform); };
	void DrawSprite(Sprite& sprite, const Matrix4x4& world, RenderDimension dimension) { EngineCore::Get()->GetRenderer()->Submit(sprite, world, dimension); };

	void DrawLine(const Vector3& start, const Vector3& end, const Vector4& color) { EngineCore::Get()->GetRenderer()->SubmitLine(start, end, color); };

	void DrawTriangle(Transform& world, Vector4& color) {
		Texture texture = EngineCore::GetWhite1x1Texture();
		Transform2D uvTransform({ 1.0f, 1.0f }, 0.0f, { 0.0f, 0.0f });
		EngineCore::Get()->GetRenderer()->SubmitTriangle(world, color, texture, uvTransform);
	}

	void DrawTriangle(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
		EngineCore::Get()->GetRenderer()->SubmitTriangle(world, color, texture, uvTransform);
	}

	void DrawQuad(Transform& world, Vector4& color) {
		Texture texture = EngineCore::GetWhite1x1Texture();
		Transform2D uvTransform({ 1.0f, 1.0f }, 0.0f, { 0.0f, 0.0f });
		EngineCore::Get()->GetRenderer()->SubmitQuad(world, color, texture, uvTransform);
	}

	void DrawQuad(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
		EngineCore::Get()->GetRenderer()->SubmitQuad(world, color, texture, uvTransform);
	}

	void DrawSphere(Transform& world, Vector4& color) {
		Texture texture = EngineCore::GetWhite1x1Texture();
		Transform2D uvTransform({ 1.0f, 1.0f }, 0.0f, { 0.0f, 0.0f });
		EngineCore::Get()->GetRenderer()->SubmitSphere(world, color, texture, uvTransform);
	}

	void DrawSphere(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform) {
		EngineCore::Get()->GetRenderer()->SubmitSphere(world, color, texture, uvTransform);
	}

	void DrawTunnel(Transform& world) {
		EngineCore::Get()->GetRenderer()->SubmitTunnel(world);
	}

	float GetDeltaTime() { return EngineCore::Get()->GetTimeManger()->GetDeltaTime(); };
	float GetTotalTime() { return EngineCore::Get()->GetTimeManger()->GetTotalTime(); };
	float GetFPS() { return EngineCore::Get()->GetTimeManger()->GetFPS(); };


	float Random(float min, float max) { return RandomGenerator::Range(min, max); };

	Vector2 GetResolution() { return EngineCore::GetResolution(); };

	bool IsKeyPress(uint8_t keyNumber) { return EngineCore::Get()->GetInput()->IsKeyPress(keyNumber); };
	bool IsKeyNone(uint8_t keyNumber) { return EngineCore::Get()->GetInput()->IsKeyNone(keyNumber); };
	bool IsKeyTrigger(uint8_t keyNumber) { return EngineCore::Get()->GetInput()->IsKeyTrigger(keyNumber); };
	bool IsKeyRelease(uint8_t keyNumber) { return EngineCore::Get()->GetInput()->IsKeyRelease(keyNumber); };

	bool IsComboTrigger(uint8_t key1, uint8_t key2) { return EngineCore::Get()->GetInput()->IsComboTrigger(key1, key2); };

	bool IsMousePress(MouseButton button) { return EngineCore::Get()->GetInput()->IsMousePress(button); };
	bool IsMouseNone(MouseButton button) { return EngineCore::Get()->GetInput()->IsMouseNone(button); };
	bool IsMouseTrigger(MouseButton button) { return EngineCore::Get()->GetInput()->IsMouseTrigger(button); };
	bool IsMouseRelease(MouseButton button) { return EngineCore::Get()->GetInput()->IsMouseRelease(button); };

	Vector2 GetMousePoint() { return EngineCore::Get()->GetInput()->GetMousePoint(); };
	Vector2 GetMouseMovement() { return EngineCore::Get()->GetInput()->GetMouseMovement(); };
	float GetMouseScroll() { return EngineCore::Get()->GetInput()->GetMouseScroll(); };


	bool IsPadPress(WORD button) { return EngineCore::Get()->GetInput()->IsPadPress(button); };
	bool IsPadTrigger(WORD button) { return EngineCore::Get()->GetInput()->IsPadTrigger(button); };
	bool IsPadRelease(WORD button) { return EngineCore::Get()->GetInput()->IsPadRelease(button); };
	bool IsPadConnected() { return EngineCore::Get()->GetInput()->IsPadConnected(); };

	Vector2 GetLeftStick() { return EngineCore::Get()->GetInput()->GetLeftStick(); };
	Vector2 GetRightStick() { return EngineCore::Get()->GetInput()->GetRightStick(); };

	GlobalVariables* GetGlobalVariables() { return GlobalVariables::GetInstance(); };


	void RegisterBehaviorTree(const std::string& name, const std::string& filePath) { EngineCore::Get()->GetAISystem()->GetBTRegistry()->RegisterData(name, filePath); };
	const std::string& GetBehaviorTreeRegisterFilePath(const std::string& name) {
		return EngineCore::Get()->GetAISystem()->GetBTRegistry()->GetData(name)->GetFilePath();
	}

#ifdef USE_IMGUI
	void BehaviorTreeDebugModeStart(const std::string& editorName, BTComponent* target) { EngineCore::Get()->GetAISystem()->GetBTRegistry()->StartDebugMode(editorName, target); };
#endif // USE_IMGUI

}
