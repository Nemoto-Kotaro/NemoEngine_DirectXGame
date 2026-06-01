#include "Scene2.h"
#include "Scene1.h"

void Scene2::Initialize() {

	defaultCamera_.transform_.translate.z = 1.0f;
	debugCamera_.transform_.translate.z = 1.0f;
	SetActiveCamera(&defaultCamera_);
}


void Scene2::Update() {

#ifdef USE_IMGUI
	ImGui::ShowDemoWindow();


	ImGui::Begin("Setting");
	if (ImGui::Button("ChangeScene")) {
		NemoEngine::ChangeScene(std::make_unique<Scene1>());
	}

	ImGui::End();
#endif // USE_IMGUI

	if (NemoEngine::IsKeyTrigger(DIK_RETURN)) {
		NemoEngine::ChangeScene(std::make_unique<Scene1>());
	}

};


void Scene2::Draw() {
	NemoEngine::DrawTunnel(transform);
}