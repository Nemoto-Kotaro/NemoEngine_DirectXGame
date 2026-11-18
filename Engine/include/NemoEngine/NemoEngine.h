#pragma once
#include <string>
#include <cstdint>
#include <memory>

#include <NemoEngine/Core/EngineSetting/EngineSetting.h>
#include <NemoEngine/Assets/Model/Model.h>
#include <NemoEngine/Assets/Sprite/Sprite.h>
#include <NemoEngine/Assets/AssetsHandle/AssetsHandle.h>
#include <NemoEngine/Audio/Sound/Sound.h>
#include <NemoEngine/Audio/Sound/SoundInstance.h>
#include <NemoEngine/Graphics/Camera/Camera.h>
#include <NemoEngine/World/Object3D/Object3D.h>
#include <NemoEngine/Graphics/Render/RenderType.h>
#include <NemoEngine/Graphics/Effects/Beam.h>
#include <NemoEngine/Graphics/PostEffect/PostEffect.h>
#include <NemoEngine/Graphics/Lighting/DirectionalLight/DirectionalLight.h>
#include <NemoEngine/Platform/Input/Input.h>
#include <NemoEngine/Math/Math.h>
#include <NemoEngine/Physics/Collision/Collider.h>
#include <NemoEngine/Physics/Collision/CollisionManager.h>
#include <NemoEngine/Physics/Collision/CollisionShape.h>
#include <NemoEngine/Core/Logger/Logger.h>
#include <NemoEngine/Core/Utility/StringUtility/StringUtility.h>
#include <NemoEngine/Scene/BaseScene/BaseScene.h>
#include <NemoEngine/Tools/Debug/GlobalVariables/GlobalVariables.h>


namespace NemoEngine {
class ParticleEmitter;
#ifdef USE_IMGUI
	class BTComponent;
#endif // USE_IMGUI

	void Initialize(const EngineSettings& settings);
	void Ran();
	void Finalize();
	void RequestExit();

	bool RegisterScene(const std::string& name, std::unique_ptr<BaseScene> (*create)());

	template<class T>
	bool RegisterScene(const std::string& name) {
		return RegisterScene(name, []() -> std::unique_ptr<BaseScene> {
			return std::make_unique<T>();
		});
	}

	// 次の更新開始時に切り替える。未登録なら予約を変更しない。
	bool ChangeScene(const std::string& name);


	//=================
	// サウンド系
	//=================

	//音声をロードする
	// 同じパスは一度だけ読み込み、Engine::Finalize まで保持する。
	const Sound& SoundLoad(const std::string& filename);

	// 音声を再生。戻り値を保持すると、その再生だけを操作できる。
	SoundInstance SoundPlay(const Sound& sound, float volume = 1.0f, bool loop = false);


	//=================
	// アセット系
	//=================

	//テクスチャをロード
	Texture TextureLoad(const std::string& filePath);
	Model ModelLoad(const std::string& filePath);
	// OBJ を使わず、エンジン標準の形状を Model として生成する。
	Model CreatePrimitiveModel(PrimitiveType primitiveType);
	Texture GetWhiteTexture1x1();

	//=================
	// レンダー系
	//=================


	//使うカメラを登録
	void SetCamera(Camera* camera);
	//ライトを登録
	void SetLight(DirectionalLight& light);

	void DrawModel(Model& model, const Transform& transform);
	void DrawModel(Model& model, const Matrix4x4& world, RenderDimension dimension);
	void DrawModel2D(Model& model, Transform& transform);
	void DrawDebugWire(Model& model, const Transform& transform);
	void DrawSprite(Sprite& sprite, const Transform2D& transform);
	void DrawSprite(Sprite& sprite, const Matrix4x4& world, RenderDimension dimension);
	void DrawParticleEmitter(ParticleEmitter& emitter);
	void DrawParticleEmitter(ParticleEmitter& emitter, const Vector3& billboardOrigin);
	void DrawLine(const Vector3& start, const Vector3& end, const Vector4& color);
	void DrawGrid(int halfCells = 10, float spacing = 1.0f);
	void DrawWireCircle(const Transform& transform, float radius, const Vector4& color);
	void DrawWireCone(const Transform& transform, float radius, float height, const Vector4& color);
	void DrawWireSphere(const Transform& transform, float radius, const Vector4& color);
	void DrawBeam(const Beam& beam);


	//=================
	// エンジンユーティリティ系
	//=================

	float GetDeltaTime();
	float GetTotalTime();
	float GetFPS();

	float Random(float min, float max);

	Vector2 GetResolution();

	//=================
	// インプット関係
	//=================

	bool IsKeyPress(uint8_t keyNumber);
	bool IsKeyNone(uint8_t keyNumber);
	bool IsKeyTrigger(uint8_t keyNumber);
	bool IsKeyRelease(uint8_t keyNumber);

	bool IsComboTrigger(uint8_t key1, uint8_t key2);

	bool IsMousePress(MouseButton button);
	bool IsMouseNone(MouseButton button);
	bool IsMouseTrigger(MouseButton button);
	bool IsMouseRelease(MouseButton button);

	Vector2 GetMousePoint();
	bool GetGameMousePoint(Vector2& point);
	Vector2 GetMouseMovement();

	float GetMouseScroll();

	bool IsPadPress(PadButton button);
	bool IsPadTrigger(PadButton button);
	bool IsPadRelease(PadButton button);
	bool IsPadConnected();

	Vector2 GetLeftStick();
	Vector2 GetRightStick();

	//=================
	// セッティング関係
	//=================

	GlobalVariables* GetGlobalVariables();

	//=================
	// AI関係
	//=================

	//ビヘイビアツリーに登録
	void RegisterBehaviorTree(const std::string& name, const std::string& filePath);
	const std::string& GetBehaviorTreeRegisterFilePath(const std::string& name);

#ifdef USE_IMGUI
	void BehaviorTreeDebugModeStart(const std::string& editorName, BTComponent* target);
#endif // USE_IMGUI


}
