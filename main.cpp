#include "Engine/Engine.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Math/Math.h"


int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	OriginalEngine::Initialize();

	uint32_t kClientWidth = OriginalEngine::GetClientWidth();
	uint32_t kClientHeight = OriginalEngine::GetClientHeight();

	//デフォルトカメラ
	Camera camera;

	//========ゲームシーン変数宣言と初期化========

	//カメラ
	camera.SetPerspective(0.78f, static_cast<float>(kClientWidth) / static_cast<float>(kClientHeight), 0.1f, 100.0f);
	camera.SetOrthographic(0.0f, 0.0f, static_cast<float>(kClientWidth), static_cast<float>(kClientHeight), 0.0f, 100.0f);
	camera.transform_ = Transform{ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-10.0f} };


	//光源(初期値ライトを利用)
	DirectionalLight directionalLight;


	Texture uvCheckerTexture = OriginalEngine::TextureLoad("resources/uvChecker.png");
	Texture monsterballTexture = OriginalEngine::TextureLoad("resources/monsterBall.png");

	//オブジェクト
	Model model("resources", "axis.obj");
	model.texture_ = uvCheckerTexture;
	model.transform_ = Transform{ {1.0f,1.0f,1.0f} ,{0.0f,3.0f,0.0f} ,{0.0f,0.0f,0.0f} };

	//スプライト
	Sprite sprite;
	sprite.uvTransform_ = { {640.0f,360.0f},0.0f,{640.0f,360.0f} };
	sprite.transform_ = Transform2D{ {1.0f,1.0f,},0.0f,{0.0f,0.0f} };
	sprite.texture_ = monsterballTexture;
	bool showSprite = true;


	bool useMonsterBall = false;

	Sound sound1 = OriginalEngine::SoundLoad("resources/Alarm01.wav");
	Sound sound2 = OriginalEngine::SoundLoad("resources/fanfare.wav");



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
		ImGui::DragFloat3("cameraRotate", &camera.transform_.rotate.x, 0.05f);
		ImGui::DragFloat3("cameraScale", &camera.transform_.scale.x, 0.05f);

		ImGui::Text("object");
		ImGui::DragFloat3("obTransform", &model.transform_.translate.x, 0.05f);
		ImGui::DragFloat3("obRotate", &model.transform_.rotate.x, 0.05f);
		ImGui::DragFloat3("obScale", &model.transform_.scale.x, 0.05f);
		ImGui::ColorEdit4("obcolor", &model.color_.x);

		ImGui::Text("sprite");
		ImGui::DragFloat2("spTransform", &sprite.transform_.position.x, 0.5f);
		ImGui::Checkbox("showSprite", &showSprite);
		ImGui::DragFloat2("spUVTranslate", &sprite.uvTransform_.position.x, 0.01f, -10.0f, 10.0f);
		ImGui::DragFloat2("spUVScale", &sprite.uvTransform_.scale.x, 0.01f, -10.0f, 10.0f);
		ImGui::SliderAngle("spUVRotate", &sprite.uvTransform_.rotation);

		ImGui::Text("light");
		ImGui::ColorEdit4("ltColor", &directionalLight.color_.x);
		ImGui::SliderFloat3("ltDirection", &directionalLight.direction_.x, -1.0f, 1.0f);
		ImGui::DragFloat("ltIntensity", &directionalLight.intensity_, 0.02f);

		if (ImGui::Button("soundPlay1")) {
			OriginalEngine::SoundPlay(sound1);
		}
		if (ImGui::Button("soundPlay2")) {
			OriginalEngine::SoundPlay(sound2);
		}


		if (OriginalEngine::GetInput().IsKeyTrigger(DIK_RETURN)) {
			useMonsterBall = !useMonsterBall;
			Logger::Log("change sprite\n");
		}

		ImGui::End();
#endif // USE_IMGUI


		directionalLight.direction_ = Vector3Math::Normalize(directionalLight.direction_);
		sprite.texture_ = useMonsterBall ? monsterballTexture : uvCheckerTexture;

		///
		///========↓描画処理ここから↓=========
		///

		OriginalEngine::SetPSOType(PSOTypeObject3D);
		OriginalEngine::SetCamera(camera);
		OriginalEngine::SetLight(directionalLight);

		OriginalEngine::Submit(model);

		if (showSprite) {
			OriginalEngine::Submit(sprite);
		}

		///
		///========↑描画処理ここまで↑=========
		///

		OriginalEngine::EndFrame();

		if (OriginalEngine::GetInput().IsKeyTrigger(DIK_ESCAPE)) {
			break;
		}

	}

	//========解放処理=========

	OriginalEngine::Finalize();

#pragma endregion

	return 0;
}

