#include "Scene1.h"
#include "nlohmann/json.hpp"

#ifdef USE_IMGUI
#include "imnodes.h"
#endif // USE_IMGUI


using json = nlohmann::json;

void Scene1::Initialize() {
	//enemy_ = std::make_unique<Enemy>();
}


void Scene1::Update() {

#ifdef USE_IMGUI
	ImGui::Begin("Enemy");
	//ImGui::Checkbox("IsNear", &enemy_->isEnemyNear_);
	ImGui::End();
	ImGui::Begin("scene1");



	if (ImGui::Button("EnemyReload")) {
		enemy_ = std::make_unique<Enemy>();
	}

	if (ImGui::Button("Strat : EnemyBTMonitor")) {
		//NemoEngine::BehaviorTreeDebugModeStart("Enemy",enemy_->GetBehaviorTree());
	}

	ImGui::End();
	ImGui::Begin("Editor");

	ImNodes::BeginNodeEditor();

	ImNodes::BeginNode(100);

	ImNodes::BeginNodeTitleBar();
	ImGui::TextUnformatted("Output Node");
	ImNodes::EndNodeTitleBar();

	ImNodes::BeginOutputAttribute(101);
	ImGui::Text("Out");
	ImNodes::EndOutputAttribute();

	ImNodes::EndNode();

	ImNodes::BeginNode(200);

	ImNodes::BeginNodeTitleBar();
	ImGui::TextUnformatted("Input Node");
	ImNodes::EndNodeTitleBar();

	ImNodes::BeginInputAttribute(201);
	ImGui::Text("In");
	ImNodes::EndInputAttribute();

	ImNodes::EndNode();



	// リンク描画
	for (const Link& link : links_) {
		ImNodes::Link(link.id, link.start_attr, link.end_attr);
	}


	ImNodes::EndNodeEditor();

	
	int startPinId, endPinId;
	//IsLinkCreatedでつながれたoutputpinとinputpinを取得できる。
	//LinkというLink描画に必要なものをまとめたstructにまとめて保存
	if (ImNodes::IsLinkCreated(&startPinId, &endPinId)) {
		Link link = { 0,startPinId, endPinId };
		links_.emplace_back(link);
	}

	ImGui::End();

#endif // USE_IMGUI

	//enemy_->Update();
};


void Scene1::Draw() {

}