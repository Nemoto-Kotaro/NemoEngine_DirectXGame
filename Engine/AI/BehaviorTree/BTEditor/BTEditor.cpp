#ifdef USE_IMGUI
#include "BTEditor.h"
#include "imgui.h"
#include "imnodes.h"
#include "Engine/NemoEngine.h"


BTEditor::BTEditor() {
	nodes_.emplace_back(std::make_unique<RootEditorNode>(GetGenerators()));
}

void BTEditor::Update() {
	ImGui::Begin("BT Editor", nullptr, ImGuiWindowFlags_NoBringToFrontOnFocus);
	DrawNodeList();
	if (ImGui::Button("SaveJson")) {
		SaveToJson();
	}

	ImGui::End();

	// Canvasパネル
	ImGui::Begin("BT Canvas");
	ImNodes::BeginNodeEditor();
	for (std::unique_ptr<EditorNode>& node : nodes_) {
		node->Update();
	}


	for (EditorLink& link : links_) {
		//Nodesがそれを知る。
		ImNodes::Link(link.linkId, link.startPinId, link.endPinId);
	}

	ImNodes::EndNodeEditor();



	//ノードの削除処理
	deleteNode();

	// 接続検知
	int startPinId, endPinId;
	if (ImNodes::IsLinkCreated(&startPinId, &endPinId)) {
		AddLink(startPinId, endPinId);
	}
	int deletedLinkId;
	if (ImNodes::IsLinkDestroyed(&deletedLinkId)) {
		RemoveLink(deletedLinkId);
	}

	ImGui::End();
}

void BTEditor::AddNode(BTNodeType type) {
	switch (type) {
		case BTNodeType::Root:
		return;

		case BTNodeType::Sequence:
		nodes_.emplace_back(std::make_unique<SequenceEditorNode>(GetGenerators()));
		break;

		case BTNodeType::Selector:
		nodes_.emplace_back(std::make_unique<SelectorEditorNode>(GetGenerators()));
		break;

		case BTNodeType::RandomSelector:
		nodes_.emplace_back(std::make_unique<RandomSelectorEditorNode>(GetGenerators()));
		break;

		case BTNodeType::WeightSelector:
		nodes_.emplace_back(std::make_unique<WeightSelectorEditorNode>(GetGenerators()));
		break;

		case BTNodeType::Inverter:
		nodes_.emplace_back(std::make_unique<InverterEditorNode>(GetGenerators()));
		break;

		case BTNodeType::Repeat:
		nodes_.emplace_back(std::make_unique<RepeatEditorNode>(GetGenerators()));
		break;

		case BTNodeType::Cooldown:
		nodes_.emplace_back(std::make_unique<CooldownEditorNode>(GetGenerators()));
		break;

		case BTNodeType::BlackboardCondition:
		nodes_.emplace_back(std::make_unique<BlackboardConditionEditorNode>(GetGenerators()));
		break;

		case BTNodeType::Action:
		nodes_.emplace_back(std::make_unique<ActionEditorNode>(GetGenerators()));
		break;

		case BTNodeType::SubTree:
		nodes_.emplace_back(std::make_unique<SubTreeEditorNode>(GetGenerators()));
		break;

		default:
		break;
	}
}

void BTEditor::DrawNodeList() {
	ImGui::Text("Nodes");
	ImGui::Separator();

	ImGui::Text("CompositeNode");
	// 追加できるノード一覧
	if (ImGui::Button("Sequence")) {
		AddNode(BTNodeType::Sequence);
	}
	if (ImGui::Button("Selector")) {
		AddNode(BTNodeType::Selector);
	}
	if (ImGui::Button("RandomSelector")) {
		AddNode(BTNodeType::RandomSelector);
	}
	if (ImGui::Button("WeightSelector")) {
		AddNode(BTNodeType::WeightSelector);
	}
	ImGui::Separator();
	ImGui::Text("DecoratorNode");
	if (ImGui::Button("Inverter")) {
		AddNode(BTNodeType::Inverter);
	}
	if (ImGui::Button("Repeat")) {
		AddNode(BTNodeType::Repeat);
	}
	if (ImGui::Button("Cooldown")) {
		AddNode(BTNodeType::Cooldown);
	}
	if (ImGui::Button("BlackboardCondition")) {
		AddNode(BTNodeType::BlackboardCondition);
	}
	ImGui::Separator();
	ImGui::Text("LeafNode");

	if (ImGui::Button("Action")) {
		AddNode(BTNodeType::Action);
	}
	if (ImGui::Button("SubTree")) {
		AddNode(BTNodeType::SubTree);
	}
}


void  BTEditor::deleteNode() {
	//選択中のノードをキー入力で削除
	if (NemoEngine::IsKeyTrigger(DIK_DELETE)) {
		std::vector<int> selectedNodes;
		//選択中のノードがすべて入る
		selectedNodes.resize(ImNodes::NumSelectedNodes());
		if (!selectedNodes.empty()) {
			ImNodes::GetSelectedNodes(selectedNodes.data());
			//選択されたノードを消していく
			for (int selectedId : selectedNodes) {
				if (nodes_.front()->nodeId == selectedId) continue;
				CleanUpLinks(selectedId);
				//ノードを精査して一致者を削除
				nodes_.erase(
					std::remove_if(nodes_.begin(), nodes_.end(),
						[selectedId](const std::unique_ptr<EditorNode>& node) {
					return node->nodeId == selectedId;
				}),
					nodes_.end()
				);
			}
		}
	}

	int hoveredNodeId = -1;
	if (ImNodes::IsNodeHovered(&hoveredNodeId) && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
		ImGui::OpenPopup("NodeContextMenu");
		rightClickedNodeId_ = hoveredNodeId; // 右クリックしたノードIDを記憶
	}

	//右クリでdeleteメニューを出して削除
	if (nodes_.front()->nodeId != rightClickedNodeId_) {
		if (ImGui::BeginPopup("NodeContextMenu")) {
			if (ImGui::MenuItem("Delete")) {
				//消すノードのLinkをクリア
				CleanUpLinks(rightClickedNodeId_);
				//ノードを精査して一致者を削除
				nodes_.erase(
					std::remove_if(nodes_.begin(), nodes_.end(),
						[this](const std::unique_ptr<EditorNode>& node) {
					return node->nodeId == rightClickedNodeId_;
				}),
					nodes_.end()
				);
			}

			ImGui::EndPopup();
		}
	}
}



void BTEditor::AddLink(int startPinId, int endPinId) {
	EditorLink link;
	link.linkId = linkIdGenerator_.Generate();
	link.startPinId = startPinId;
	link.endPinId = endPinId;
	links_.emplace_back(link);

}

void BTEditor::RemoveLink(int linkId) {
	links_.erase(
		std::remove_if(links_.begin(), links_.end(),
			[linkId](const EditorLink& link) {
		return link.linkId == linkId;
	}),
		links_.end()
	);
}

void BTEditor::CleanUpLinks(int deletedNodeId) {
	// 削除されたノードに関連するLinkを全部消す
	links_.erase(
		std::remove_if(links_.begin(), links_.end(),
			[deletedNodeId, this](const EditorLink& link) {
		//Linkをすべて精査。自分の持ち主を探す
		//見つけた持ち主のIDが消すものと一致で削除
		EditorNode* node = FindNodeByPinId(link.startPinId);
		if (node && node->nodeId == deletedNodeId) { return true; };
		node = FindNodeByPinId(link.endPinId);
		if (node && node->nodeId == deletedNodeId) { return true; };

		return false;
	}),
		links_.end()
	);
}

//そのPinの持ち主を探す
EditorNode* BTEditor::FindNodeByPinId(int pinId) {
	for (std::unique_ptr<EditorNode>& node : nodes_) {
		if (node->HasPin(pinId)) return node.get();
	}

	return nullptr;
}

//親ノードにつながっている子ノードを探す
EditorNode* BTEditor::FindChildNode(int outputPinId) {
	//startPinId=outputPinIdのLinkを探す
	for (EditorLink& link : links_) {
		if (link.startPinId == outputPinId) {
			// endPinIdを持つノードを探す
			return FindNodeByPinId(link.endPinId);
		}
	}
	return nullptr;
}


void BTEditor::SaveToJson() {
	EditorNode* root = nodes_.front().get();
	nlohmann::json json = SerializeNode(root);

	// 未接続ノードの警告
	// TODO: 実装

	// ファイルに書き出し
	std::ofstream file("resources/AIAssets/BT.json");
	if (!file.is_open()) {
		Logger::Log("SaveToJson: Failed to open file\n");
		return;
	}

	file << json.dump(4); // インデント4でフォーマット
	file.close();

	Logger::Log("SaveToJson: Success\n");
}


nlohmann::json BTEditor::SerializeNode(EditorNode* node) {
	nlohmann::json json;
	json["type"] = node->GetType();
	json["nodeId"] = node->nodeId;
	// 固有データを書き出す
	node->SerializeExtra(json);

	// Composite系
	CompositeEditorNode* composite = dynamic_cast<CompositeEditorNode*>(node);
	if (composite) {
		json["children"] = nlohmann::json::array();
		for (auto& pin : composite->outputPins) {
			EditorNode* child = FindChildNode(pin.pinId);
			if (child) {
				nlohmann::json childJson = SerializeNode(child);
				// weightとblackboardKeyを子のJSONに追加
				childJson["weight"] = pin.weight;
				if (!pin.blackboardKey.empty()) {
					childJson["blackboardKey"] = pin.blackboardKey;
				}

				json["children"].emplace_back(childJson);
			}
		}
	}

	// Decorator系
	DecoratorEditorNode* decorator = dynamic_cast<DecoratorEditorNode*>(node);
	if (decorator) {
		EditorNode* child = FindChildNode(decorator->outputPinId);
		if (child) {
			json["child"] = SerializeNode(child);
		}
	}

	return json;
}

#endif // USE_IMGUI