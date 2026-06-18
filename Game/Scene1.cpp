#include "Scene1.h"
#include "nlohmann/json.hpp"

#ifdef USE_IMGUI
#include "imnodes.h"
#endif // USE_IMGUI


using json = nlohmann::json;

void Scene1::Initialize() {
	model.texture_ = texture;
}


void Scene1::Update() {

#ifdef USE_IMGUI	
	ImGui::Begin("scene1");
	ImGuiUtility::EditTransform(transform, rotation, "trans");
	ImGui::End();
#endif // USE_IMGUI


};


void Scene1::Draw() {
	NemoEngine::DrawModel(model,transform);
}