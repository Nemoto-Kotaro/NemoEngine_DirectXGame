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

	//オブジェクト
	Model model("resources", "axis.obj");
	model.texture_ = uvCheckerTexture;
	model.transform_ = Transform{ {1.0f,1.0f,1.0f} ,QuaternionMath::Identity() ,{0.0f,0.0f,0.0f} };
	model.rotationEdit_ = QuaternionMath::ToEuler(model.transform_.rotation);

	//スプライト
	Sprite sprite;
	sprite.uvTransform_ = { {1.0f,1.0f,},0.0f,{0.0f,0.0f} };
	sprite.transform_ = { {640.0f,360.0f},0.0f,{640.0f,360.0f} };
	sprite.texture_ = monsterBallTexture;
	bool showSprite = true;


	bool useMonsterBall = false;
	Sound sound1 = NemoEngine::SoundLoad("resources/Alarm01.wav");
	Sound sound2 = NemoEngine::SoundLoad("resources/fanfare.wav");



	//--------------------
	//メインループ
	//--------------------

	while (NemoEngine::ProcessMessage()) {
		NemoEngine::BeginFrame();

		//========ゲーム処理========




#ifdef USE_IMGUI
		ImGui::ShowDemoWindow();

		ImGui::Begin("Setting");
		ImGui::Text("camera");
		ImGuiUtility::EditTransform(camera.transform_,camera.rotationEdit_,"camera");

		ImGui::Text("object");
		ImGuiUtility::EditTransform(model.transform_, model.rotationEdit_, "obj");
		ImGui::ColorEdit4("objColor", &model.color_.x);

		ImGui::Text("sprite");
		ImGui::Checkbox("showSprite", &showSprite);
		ImGuiUtility::EditTransform2D(sprite.transform_,"sprite");
		ImGuiUtility::EditUVTransform2D(sprite.uvTransform_,"sprite");
		ImGui::ColorEdit4("spriteColor", &sprite.color_.x);

		ImGui::Text("light");
		ImGui::ColorEdit4("ltColor", &directionalLight.color_.x);
		ImGui::SliderFloat3("ltDirection", &directionalLight.direction_.x, -1.0f, 1.0f);
		ImGui::DragFloat("ltIntensity", &directionalLight.intensity_, 0.02f);

		if (ImGui::Button("soundPlay1")) {
			NemoEngine::SoundPlay(sound1);
		}
		if (ImGui::Button("soundPlay2")) {
			NemoEngine::SoundPlay(sound2);
		}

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
		sprite.texture_ = useMonsterBall ? monsterBallTexture : uvCheckerTexture;



		///
		///========↓描画処理ここから↓=========
		///

		//これなくしたい
		NemoEngine::SetPSOType(PSOType::Object3D);

		NemoEngine::SetCamera(activeCamera);

		NemoEngine::Draw(model);

		if (showSprite) {
			NemoEngine::Draw(sprite);
		}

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

