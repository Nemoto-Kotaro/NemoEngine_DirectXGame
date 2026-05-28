#include "Engine/Engine.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Math/Math.h"


int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	//解像度
	WindowSize resolution_ = { 1920,1080 };
	OriginalEngine::Initialize(resolution_);


	//光源
	DirectionalLight directionalLight;
	NemoEngine::SetLight(directionalLight);
	float windowWidth = static_cast<float>(resolution_.width);
	float windowHeight = static_cast<float>(resolution_.height);

	//デフォルトでセット
	Camera camera;
	camera.Initialize(static_cast<float>(resolution_.width), static_cast<float>(resolution_.height));
	Camera* activeCamera = &camera;

#ifdef _DEBUG
	DebugCamera debugCamera;
	debugCamera.Initialize(static_cast<float>(resolution_.width), static_cast<float>(resolution_.height));
	activeCamera = &debugCamera;
#endif // _DEBUG


	//========ゲームシーン変数宣言と初期化========

	Texture uvCheckerTexture = NemoEngine::TextureLoad("resources/uvChecker.png");
	Texture monsterBallTexture = NemoEngine::TextureLoad("resources/monsterBall.png");

	//オブジェクト
	Model model("resources", "axis.obj");
	model.texture_ = uvCheckerTexture;
	model.transform_ = Transform{ {1.0f,1.0f,1.0f} ,QuaternionMath::Identity() ,{0.0f,0.0f,0.0f} };

	//スプライト
	Sprite sprite;
	sprite.uvTransform_ = { {1.0f,1.0f,},0.0f,{0.0f,0.0f} };
	sprite.transform_ = { {640.0f,360.0f},0.0f,{640.0f,360.0f} };
	sprite.texture_ = monsterBallTexture;
	bool showSprite = true;


	bool useMonsterBall = false;
	Sound sound1 = NemoEngine::SoundLoad("resources/Alarm01.wav");
	Sound sound2 = NemoEngine::SoundLoad("resources/fanfare.wav");

	Vector3 rotationEuler = QuaternionMath::ToEuler(model.transform_.rotation);


	//--------------------
	//メインループ
	//--------------------

	while (OriginalEngine::ProcessMessage()) {
		OriginalEngine::BeginFrame();

		//========ゲーム処理========




#ifdef USE_IMGUI
		ImGui::ShowDemoWindow();

		ImGui::Begin("Setting");
		ImGui::Text("camera");
		ImGui::DragFloat3("cameraTransform", &camera.transform_.translate.x, 0.05f);
		ImGui::DragFloat3("cameraRotate", &camera.transform_.rotation.x, 0.05f);
		ImGui::DragFloat3("cameraScale", &camera.transform_.scale.x, 0.05f);

		ImGui::Text("object");
		ImGui::DragFloat3("obTransform", &model.transform_.translate.x, 0.05f);

		if (ImGui::DragFloat3("obRotate", &rotationEuler.x, 0.05f) ){
			model.transform_.rotation = QuaternionMath::FromEuler(rotationEuler);
		};

		ImGui::DragFloat3("obScale", &model.transform_.scale.x, 0.05f);
		ImGui::ColorEdit4("obcolor", &model.color_.x);

		ImGui::Text("sprite");
		ImGui::Checkbox("showSprite", &showSprite);
		ImGui::DragFloat2("spTransform", &sprite.transform_.position.x, 0.5f);
		ImGui::DragFloat2("spUVTranslate", &sprite.uvTransform_.position.x, 0.01f);
		ImGui::SliderAngle("spUVRotate", &sprite.uvTransform_.rotation);
		ImGui::DragFloat2("spUVScale", &sprite.uvTransform_.scale.x, 0.01f);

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

		NemoEngine::SetPSOType(PSOType::Object3D);

		NemoEngine::SetCamera(activeCamera);

		NemoEngine::Draw(model);

		if (showSprite) {
			NemoEngine::Draw(sprite);
		}

		///
		///========↑描画処理ここまで↑=========
		///

		OriginalEngine::EndFrame();

		if (NemoEngine::IsKeyTrigger(DIK_ESCAPE)) {
			break;
		}

	}

	//========解放処理=========

	OriginalEngine::Finalize();

#pragma endregion

	return 0;
}

