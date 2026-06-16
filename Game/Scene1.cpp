#include "Scene1.h"
#include "nlohmann/json.hpp"

#ifdef USE_IMGUI
#include "imnodes.h"
#endif // USE_IMGUI


using json = nlohmann::json;

void Scene1::Initialize() {
	enemy_ = std::make_unique<Enemy>();
	enemy_->Initialize(&defaultCamera_);
	player_ = std::make_unique<Player>();
	player_->Initialize(&defaultCamera_);
	sprite_.material_.color = Vector4({ 0.0f,0.0f,0.0f,1.0f });
}


void Scene1::Update() {

#ifdef USE_IMGUI
	ImGui::Begin("scene1");


	if (ImGui::Button("EnemyReload")) {
		enemy_ = std::make_unique<Enemy>();
	}

	if (ImGui::Button("Strat : EnemyBTMonitor")) {
		NemoEngine::BehaviorTreeDebugModeStart("Enemy", enemy_->GetBehaviorTree());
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

	player_->Update();
	enemy_->Update(player_->transform_.position.x);


};


void Scene1::Draw() {
	NemoEngine::DrawSprite(sprite_, { {1280.0f,720.0f }, 0.0f,{640.0f,360.0f} });
	NemoEngine::DrawSprite(spriteGround_, { {1280.0f,200.0f }, 0.0f,{640.0f,100.0f} });
	enemy_->Draw();
	player_->Draw();
}