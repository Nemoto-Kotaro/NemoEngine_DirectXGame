#include <NemoEngine/NemoEngine.h>
#include "Core/EngineCore/EngineCore.h"
#include "Core/Random/Random.h"
#include <cmath>



namespace NemoEngine {
	void Initialize(const EngineSettings& settings) { EngineCore::Initialize(settings); }
	void Ran() { EngineCore::Ran(); };
	void Finalize() { EngineCore::Finalize(); }
	void RequestExit() { EngineCore::RequestExit(); }


	bool RegisterScene(const std::string& name, std::unique_ptr<BaseScene> (*create)()) {
		return EngineCore::GetSceneManager()->RegisterScene(name, create);
	}

	bool ChangeScene(const std::string& name) {
		return EngineCore::GetSceneManager()->ChangeScene(name);
	}

	const Sound& SoundLoad(const std::string& filename) { return EngineCore::Get()->GetSoundManger()->Load(filename); };
	SoundInstance SoundPlay(const Sound& sound, float volume, bool loop) { return EngineCore::Get()->GetSoundManger()->Play(sound, volume, loop); };

	Texture TextureLoad(const std::string& filePath) { return EngineCore::Get()->GetAssetsManger()->GetTextureLoader()->Load(filePath); };
	Model ModelLoad(const std::string& filePath) { return EngineCore::Get()->GetAssetsManger()->LoadModel(filePath); };
	Model CreatePrimitiveModel(PrimitiveType primitiveType) { return EngineCore::Get()->GetAssetsManger()->CreatePrimitiveModel(primitiveType); };
	Texture GetWhiteTexture1x1() { return EngineCore::Get()->GetAssetsManger()->GetTextureLoader()->GetWhite1x1Texture(); };

	void SetLight(DirectionalLight& light) { EngineCore::Get()->GetRenderer()->SetLight(light); };
	void SetCamera(Camera* camera) { EngineCore::Get()->GetRenderer()->SetCamera(camera); };


	void DrawModel(Model& model, const Transform& transform) { EngineCore::Get()->GetRenderer()->Submit(model, transform); };
	void DrawModel(Model& model, const Matrix4x4& world, RenderDimension dimension) { EngineCore::Get()->GetRenderer()->Submit(model, world, dimension); };
	void DrawModel2D(Model& model, Transform& transform) { EngineCore::Get()->GetRenderer()->Submit2D(model, transform); };
	void DrawDebugWire(Model& model, const Transform& transform) { EngineCore::Get()->GetRenderer()->SubmitDebugWire(model, transform); };
	void DrawSprite(Sprite& sprite, const Transform2D& transform) { EngineCore::Get()->GetRenderer()->Submit(sprite, transform); };
	void DrawSprite(Sprite& sprite, const Matrix4x4& world, RenderDimension dimension) { EngineCore::Get()->GetRenderer()->Submit(sprite, world, dimension); };
	void DrawParticleEmitter(ParticleEmitter& emitter) { EngineCore::Get()->GetRenderer()->SubmitEmitter(emitter); }
	void DrawParticleEmitter(ParticleEmitter& emitter, const Vector3& billboardOrigin) {
		EngineCore::Get()->GetRenderer()->SubmitEmitter(emitter, &billboardOrigin);
	}
	void DrawBeam(const Beam& beam) { EngineCore::Get()->GetRenderer()->SubmitBeam(beam); }
	void ApplyPostEffect(const PostEffect& effect) { EngineCore::Get()->GetRenderer()->SubmitPostEffect(effect); }

	void DrawLine(const Vector3& start, const Vector3& end, const Vector4& color) { EngineCore::Get()->GetRenderer()->SubmitLine(start, end, color); };

	void DrawGrid(int halfCells, float spacing) {
		if (halfCells <= 0 || !std::isfinite(spacing) || spacing <= 0.0f) {
			return;
		}

		const float extent = halfCells * spacing;
		if (!std::isfinite(extent)) {
			return;
		}

		const Vector4 gridColor{ 0.24f, 0.27f, 0.32f, 1.0f };
		for (int i = -halfCells; i < halfCells; ++i) {
			if (i == 0) {
				continue;
			}

			const float offset = i * spacing;
			DrawLine({ -extent, 0, offset }, { extent, 0, offset }, gridColor);
			DrawLine({ offset, 0, -extent }, { offset, 0, extent }, gridColor);
		}
		DrawLine({ -extent, 0, extent }, { extent, 0, extent }, gridColor);
		DrawLine({ extent, 0, -extent }, { extent, 0, extent }, gridColor);
		DrawLine({ -extent, 0, 0 }, { extent, 0, 0 }, { 0.75f, 0.25f, 0.25f, 1.0f });
		DrawLine({ 0, 0, -extent }, { 0, 0, extent }, { 0.25f, 0.45f, 0.8f, 1.0f });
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
	bool GetGameMousePoint(Vector2& point) {
		return EngineCore::GetRenderer()->MapGamePoint(GetMousePoint(), point);
	}
	Vector2 GetMouseMovement() { return EngineCore::Get()->GetInput()->GetMouseMovement(); };
	float GetMouseScroll() { return EngineCore::Get()->GetInput()->GetMouseScroll(); };


	bool IsPadPress(PadButton button) { return EngineCore::Get()->GetInput()->IsPadPress(button); };
	bool IsPadTrigger(PadButton button) { return EngineCore::Get()->GetInput()->IsPadTrigger(button); };
	bool IsPadRelease(PadButton button) { return EngineCore::Get()->GetInput()->IsPadRelease(button); };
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
