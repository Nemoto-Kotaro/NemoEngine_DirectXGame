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

    static char editorNameBuf[256] = "";
    static char filePathBuf[256] = "";
    ImGui::InputText("Editor Name", editorNameBuf, sizeof(editorNameBuf));
    ImGui::InputText("File Path", filePathBuf, sizeof(filePathBuf));

    if (ImGui::Button("Add Editor")) {
        std::string name(editorNameBuf);
        std::string path(filePathBuf);

        // .jsonが末尾になければ追加
        if (path.size() < 5 || path.substr(path.size() - 5) != ".json") {
            path += ".json";
        }

        if (!name.empty() && !path.empty()) {
            // BTRegistryに登録
            NemoEngine::RegisterBehaviorTree(name, path);

            // 入力をクリア
            editorNameBuf[0] = '\0';
            filePathBuf[0] = '\0';
        }
    }

	ImGui::End();

#endif // USE_IMGUI

	enemy_->Update();

    
};


void Scene1::Draw() {
    enemy_->Draw();
}