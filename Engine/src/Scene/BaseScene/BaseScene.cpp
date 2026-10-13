#include <NemoEngine/Scene/BaseScene/BaseScene.h>
#include <NemoEngine/NemoEngine.h>

#ifdef USE_IMGUI
#include <imgui.h>
#endif

namespace NemoEngine {

void BaseScene::SceneInitialize() {

	Vector2 resolution = NemoEngine::GetResolution();
	defaultCamera_.Initialize(resolution.x, resolution.y);
	activeCamera_ = &defaultCamera_;
	followCamera_ = &defaultCamera_;
	NemoEngine::SetLight(directionalLight_);


#ifdef NEMO_DEV_TOOLS
	debugCamera_.Initialize(resolution.x, resolution.y);
#endif // NEMO_DEV_TOOLS

	//継承クラスの初期化
	Initialize();
}



void BaseScene::SceneUpdate() {

	//継承クラスのアップデート呼び出し
	Update();

#ifdef USE_IMGUI

	ImGui::Begin("BaseSceneEdit");
#ifdef NEMO_DEV_TOOLS
	ImGui::Text("F3 : Debug Camera (%s)", activeCamera_ == &debugCamera_ ? "ON" : "OFF");
	if (ImGui::Button("DebugCameraReset")) {
		debugCamera_.Reset();
	}

	if (ImGui::Button("DebugCamera:SetGameCamera")) {
		debugCamera_.SetTransform(followCamera_->GetTransform());
	}
#endif // NEMO_DEV_TOOLS

	ImGui::Text("CameraTranslate:X %.2f,Y %.2f,Z %.2f", activeCamera_->GetTransform().translate.x, activeCamera_->GetTransform().translate.y, activeCamera_->GetTransform().translate.z);


	ImGui::Text("light");
	ImGui::ColorEdit4("ltColor", &directionalLight_.color_.x);
	ImGui::SliderFloat3("ltDirection", &directionalLight_.direction_.x, -1.0f, 1.0f);
	ImGui::DragFloat("ltIntensity", &directionalLight_.intensity_, 0.02f);


	ImGui::End();

#endif // USE_IMGUI

	activeCamera_->Update();


#ifdef NEMO_DEV_TOOLS
	//デバックカメラへの切り替え
	if (NemoEngine::IsKeyTrigger(DIK_F3)) {
		if (activeCamera_ == &debugCamera_) {
			activeCamera_ = followCamera_;
		} else {
			activeCamera_ = &debugCamera_;
		}
	}

#endif // NEMO_DEV_TOOLS



	directionalLight_.direction_ = Vector3Math::Normalize(directionalLight_.direction_);

	PostUpdate();
	activeCamera_->PostUpdate();


}


void BaseScene::SceneDraw() {
	NemoEngine::SetCamera(activeCamera_);


	//継承クラスのDraw呼び出し
	Draw();
}

void BaseScene::SetActiveCamera(Camera* camera) {
	activeCamera_ = camera;
	followCamera_ = camera;
};


void BaseScene::AxisDraw() {
#ifdef NEMO_DEV_TOOLS
	activeCamera_->DrawAxis();
#endif // NEMO_DEV_TOOLS
}

} // namespace NemoEngine
