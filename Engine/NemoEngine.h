#pragma once
#include <string>
#include <cstdint>
#include <memory>

#include "Engine/Graphics/GraphicsComponent/GraphicsComponent.h"
#include "Engine/Assets/Model/Model.h"
#include "Engine/Assets/Sprite/Sprite.h"
#include "Engine/Assets/AssetsHandle/AssetsHandle.h"
#include "Engine/Audio/Sound/Sound.h"
#include "Engine/Graphics/Camera/Camera.h"
#include "Engine/Graphics/Lighting/DirectionalLight/DirectionalLight.h"
#include "Engine/Input/Input.h"
#include "Engine/Math/Math.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Utility/StringUtility/StringUtility.h"
#include "Engine/Core/Scene/SceneManager/SceneManager.h"
#include "Engine/Debug/GlobalVariables/GlobalVariables.h"
#include "Engine/Utility/Geometry/Geometry.h"
#include "Engine/Utility/Geometry/CollisionCheck.h"

#ifdef USE_IMGUI
#include "Engine/Debug/ImGuiUtility/ImGuiUtility.h"
#include "imgui.h"
class BTComponent;
#endif // USE_IMGUI

#ifdef _DEBUG
#include "Engine/Debug/DebugCamera/DebugCamera.h"
#include "Engine/Debug/DebugUtility/DebugUtility.h"
#endif // _DEBUG


namespace NemoEngine {
	void Initialize(WindowSize resolution, WindowSize windowSize);
	void Ran();
	void Finalize();

	//シーン切り替え(初期化にも使える)
	void ChangeScene(std::unique_ptr<BaseScene> scene);


	//=================
	// サウンド系
	//=================

	//音声をロードする
	Sound SoundLoad(const std::string& filename);

	//音声を再生
	void SoundPlay(const Sound& sound);


	//=================
	// アセット系
	//=================

	//テクスチャをロード
	Texture TextureLoad(const std::string& filePath);
	Model ModelLoad(const std::string& filePath);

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
	void DrawSprite(Sprite& sprite, const Transform2D& transform);
	void DrawSprite(Sprite& sprite, const Matrix4x4& world, RenderDimension dimension);
	void DrawLine(const Vector3& start, const Vector3& end, const Vector4& color);
	void DrawTriangle(Transform& world, Vector4& color);
	void DrawTriangle(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform);
	void DrawQuad(Transform& world, Vector4& color);
	void DrawQuad(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform);
	void DrawSphere(Transform& world, Vector4& color);
	void DrawSphere(Transform& world, Vector4& color, const Texture& texture, const Transform2D& uvTransform);
	void DrawTunnel(Transform& world);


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
	Vector2 GetMouseMovement();

	float GetMouseScroll();

	bool IsPadPress(WORD button);
	bool IsPadTrigger(WORD button);
	bool IsPadRelease(WORD button);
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
