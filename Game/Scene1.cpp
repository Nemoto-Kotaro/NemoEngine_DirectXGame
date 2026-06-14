#include "Scene1.h"
#include "nlohmann/json.hpp"

#ifdef USE_IMGUI
#include "imnodes.h"
#endif // USE_IMGUI


using json = nlohmann::json;

void Scene1::Initialize() {
	enemy_ = std::make_unique<Enemy>();
}


void Scene1::Update() {

#ifdef USE_IMGUI
	ImGui::Begin("scene1");


	ImGui::Checkbox("IsNear", &enemy_->isEnemyNear_);

	if (ImGui::Button("EnemyReload")) {
		enemy_ = std::make_unique<Enemy>();
	}

	if (ImGui::Button("Strat : EnemyBTMonitor")) {
		NemoEngine::BehaviorTreeDebugModeStart("Enemy",enemy_->GetBehaviorTree());
	}

	ImGui::End();

#endif // USE_IMGUI

	enemy_->Update();
};


void Scene1::Draw() {
}