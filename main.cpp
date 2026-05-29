#include "Engine/NemoEngine.h"


int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	
	//解像度
	WindowSize resolution_ = { 1920,1080 };
	//ウィンドウサイズ
	WindowSize windowSize = { 1920,1080 };
	NemoEngine::Initialize(resolution_,windowSize);



	//========ゲームシーン変数宣言と初期化========

	//光源
	DirectionalLight directionalLight;
	NemoEngine::SetLight(directionalLight);

	//デフォルトカメラ
	Camera camera;
	camera.Initialize(static_cast<float>(resolution_.width), static_cast<float>(resolution_.height));
	Camera* activeCamera = &camera;

#ifdef _DEBUG
	DebugCamera debugCamera;
	debugCamera.Initialize(static_cast<float>(resolution_.width), static_cast<float>(resolution_.height));
	activeCamera = &debugCamera;
#endif // _DEBUG



	Texture uvCheckerTexture = NemoEngine::TextureLoad("resources/uvChecker.png");
	Texture monsterBallTexture = NemoEngine::TextureLoad("resources/monsterBall.png");




	//--------------------
	//メインループ
	//--------------------

	while (NemoEngine::ProcessMessage()) {
		NemoEngine::BeginFrame();

		//========ゲーム処理========




#ifdef USE_IMGUI
		ImGui::ShowDemoWindow();

		if (activeCamera == &camera) {
			ImGui::Begin("cameraEdit");
			ImGuiUtility::EditTransform(camera.transform_, camera.rotationEdit_, "camera");
			ImGui::End();
		}

		ImGui::Begin("Setting");

		ImGui::Text("light");
		ImGui::ColorEdit4("ltColor", &directionalLight.color_.x);
		ImGui::SliderFloat3("ltDirection", &directionalLight.direction_.x, -1.0f, 1.0f);
		ImGui::DragFloat("ltIntensity", &directionalLight.intensity_, 0.02f);


		ImGui::End();
#endif // USE_IMGUI

#ifdef _DEBUG
		if (NemoEngine::IsKeyTrigger(DIK_RETURN)) {
			if (activeCamera == &debugCamera) {
				activeCamera = &camera;
			} else {
				activeCamera = &debugCamera;
			}
		}
#endif // _DEBUG


		activeCamera->Update();
		directionalLight.direction_ = Vector3Math::Normalize(directionalLight.direction_);



		///
		///========↓描画処理ここから↓=========
		///

		//これなくしたい
		NemoEngine::SetPSOType(PSOType::Object3D);

		NemoEngine::SetCamera(activeCamera);


		///
		///========↑描画処理ここまで↑=========
		///

		NemoEngine::EndFrame();

		if (NemoEngine::IsKeyTrigger(DIK_ESCAPE)) {
			break;
		}

	}

	//========解放処理=========

	NemoEngine::Finalize();

#pragma endregion

	return 0;
}

