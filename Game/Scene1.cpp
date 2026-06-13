#include "Scene1.h"
#include "nlohmann/json.hpp"

#ifdef USE_IMGUI
#include "imnodes.h"
#endif // USE_IMGUI


using json = nlohmann::json;

void Scene1::Initialize() {

	model = NemoEngine::ModelLoad("resources/axis.obj");
	model.material_.psoType = PSOType::Opaque;
	model.material_.enableLighting = true;
	model1 = NemoEngine::ModelLoad("resources/axis.obj");
	model1.material_.psoType = PSOType::Transparent;
	model1.material_.enableLighting = true;
	color.w = 0.5f;

	enemy_ = std::make_unique<Enemy>();
}


void Scene1::Update() {

#ifdef USE_IMGUI
	ImGui::Begin("scene1");

	ImGuiUtility::EditTransform(trans, rot, "trans");
	ImGui::ColorEdit4("color", &model.material_.color.x);

	ImGuiUtility::EditTransform(trans1, rot1, "trans1");
	ImGui::ColorEdit4("color1", &model1.material_.color.x);

	ImGuiUtility::EditTransform(trans2, rot2, "trans2");
	ImGui::ColorEdit4("color2", &color.x);

	if (ImGui::Button("EnemyReload")) {
		enemy_ = std::make_unique<Enemy>();
	}

	if (ImGui::Button("EnemyDebug")) {
		NemoEngine::BehaviorTreeDebugModeStart("Enemy",enemy_->GetBehaviorTree());
	}

	ImGui::End();

#endif // USE_IMGUI

	enemy_->Update();
};


void Scene1::Draw() {
	NemoEngine::Draw(model,trans);
	NemoEngine::Draw(model1,trans1);
	NemoEngine::DrawTriangle(trans2,color);
}