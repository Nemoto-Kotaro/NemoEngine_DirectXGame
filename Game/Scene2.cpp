#include "Scene2.h"
#include "Scene1.h"

void Scene2::Initialize() {

	defaultCamera_.transform_.translate.z = 1.0f;
	debugCamera_.transform_.translate.z = 1.0f;
	SetActiveCamera(&defaultCamera_);
}


void Scene2::Update() {

	float delta = rotateSpeed_ * NemoEngine::GetDeltaTime();

	Quaternion rotDelta = QuaternionMath::AxisAngle({ 0.0f, 0.0f, -1.0f }, delta);
	transform.rotation = transform.rotation * rotDelta;

#ifdef USE_IMGUI
	ImGui::ShowDemoWindow();


	ImGui::Begin("Setting");
	if (ImGui::Button("ChangeScene")) {
		NemoEngine::ChangeScene(std::make_unique<Scene1>());
	}

	//適当な範囲
	float radius = 1.7f;
	ImGui::Text("camera");
	ImGui::SliderFloat2("position", &defaultCamera_.transform_.translate.x, -radius, radius);

	ImGui::Text("model");
	ImGui::DragFloat("rotateSpeedZ", &rotateSpeed_, 0.02f);

	ImGui::End();
#endif // USE_IMGUI

	if (NemoEngine::IsKeyTrigger(DIK_RETURN)) {
		NemoEngine::ChangeScene(std::make_unique<Scene1>());
	}

};


void Scene2::Draw() {
	NemoEngine::DrawTunnel(transform);
}