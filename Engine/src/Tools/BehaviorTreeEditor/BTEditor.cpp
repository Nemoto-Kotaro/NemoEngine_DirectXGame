#ifdef USE_IMGUI
#include "BTEditor.h"
#include "imgui.h"
#include <NemoEngine/NemoEngine.h>
#include <NemoEngine/AI/BehaviorTree/BTComponent/BTComponent.h>
#include <NemoEngine/AI/BehaviorTree/CompositeNode/CompositeNode.h>
#include <NemoEngine/AI/BehaviorTree/DecoratorNode/DecoratorNode.h>
#include <NemoEngine/AI/BehaviorTree/BTRegistry.h>
#include <fstream>
#include <filesystem>


namespace NemoEngine {

BTEditor::BTEditor() {
	imnodesContext_ = ImNodes::EditorContextCreate();
	ImNodes::EditorContextSet(imnodesContext_);
	nodes_.emplace_back(std::make_unique<RootEditorNode>(GetGenerators()));
}


BTEditor::~BTEditor() {
	ImNodes::EditorContextFree(imnodesContext_);
}

void BTEditor::Update() {
	if (isEditorOpen_) {


		bool isSelect = false;
		bool isCanvasRightClick = false;
		std::string canvasName = editorName_ + std::string(": BT Canvas");
		ImNodes::EditorContextSet(imnodesContext_);
		ImGui::Begin(canvasName.c_str(), &isEditorOpen_, ImGuiWindowFlags_NoBringToFrontOnFocus);

		if (ImGui::IsWindowFocused()) {
			isSelect = true;
		}

		if (editorMode_ == BTEditorMode::Debug) {
			ImNodes::PushColorStyle(ImNodesCol_GridBackground,
				IM_COL32(20, 20, 20, 255)); // 暗い背景
			ImNodes::PushColorStyle(ImNodesCol_GridLine,
				IM_COL32(40, 40, 40, 255)); // 暗いグリッド線
		}

		ImNodes::BeginNodeEditor();
		if (ImNodes::IsEditorHovered()) {
			if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
				isSelect = true;
			}

			if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
				isCanvasRightClick = true;
			}
		}


		switch (editorMode_) {
			case BTEditorMode::Edit:
			UpdateEditNode();
			break;
			case BTEditorMode::Debug:
			UpdateDebugNode();
			break;
			default:
			break;
		}


		ImNodes::EndNodeEditor();

		if (editorMode_ == BTEditorMode::Debug) {
			ImNodes::PopColorStyle();
			ImNodes::PopColorStyle();
		}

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

		int selectedCount = ImNodes::NumSelectedNodes();
		if (!registry_->GetIsBTToolsOpen_() && selectedCount == 0 && isCanvasRightClick) {
			ImGui::OpenPopup("EditorPanlMenu");
		}

		if (ImGui::BeginPopup("EditorPanlMenu")) {
			if (ImGui::MenuItem("Open BT Tools")) {
				registry_->SetIsBTToolsOpen_(true);
			}


			ImGui::EndPopup();
		}

		ImGui::End();

		//エディターが前面に来る
		if (isSelect) {
			registry_->SetSelectedEditor(this);
		}
	}
}



void BTEditor::UpdateEditNode() {
	for (std::unique_ptr<EditorNode>& node : nodes_) {
		node->Update();
	}

	for (EditorLink& link : links_) {
		ImNodes::Link(link.linkId, link.startPinId, link.endPinId);
	}
}

void BTEditor::UpdateDebugNode() {
	if (!debugTarget_) { UpdateEditNode(); return; }


	if (debugTarget_->GetUsedRunningShortcut()) {
		BTNode* runningNode = debugTarget_->GetPrevRunningNode();
		UpdateDebugRunning(runningNode);
	} else {
		UpdateDebugNormal();
	}
}


std::unique_ptr<EditorNode> BTEditor::CreateNode(BTNodeType type) {
	switch (type) {
		case BTNodeType::Root:
		return nullptr;

		case BTNodeType::Sequence:
		return std::make_unique<SequenceEditorNode>(GetGenerators());
		break;

		case BTNodeType::Selector:
		return std::make_unique<SelectorEditorNode>(GetGenerators());
		break;

		case BTNodeType::RandomSelector:
		return std::make_unique<RandomSelectorEditorNode>(GetGenerators());
		break;

		case BTNodeType::WeightSelector:
		return std::make_unique<WeightSelectorEditorNode>(GetGenerators());
		break;

		case BTNodeType::Inverter:
		return std::make_unique<InverterEditorNode>(GetGenerators());
		break;

		case BTNodeType::Repeat:
		return std::make_unique<RepeatEditorNode>(GetGenerators());
		break;

		case BTNodeType::Cooldown:
		return std::make_unique<CooldownEditorNode>(GetGenerators());
		break;

		case BTNodeType::BlackboardCondition:
		return std::make_unique<BlackboardConditionEditorNode>(GetGenerators());
		break;

		case BTNodeType::Action:
		return std::make_unique<ActionEditorNode>(GetGenerators());
		break;

		case BTNodeType::SubTree:
		return std::make_unique<SubTreeEditorNode>(GetGenerators());
		break;

		default:
		return nullptr;
		break;
	}
}

void BTEditor::DrawNodeList() {
	if (editorMode_ == BTEditorMode::Debug) {
		ImGui::BeginDisabled();
	};

	ImGui::Text("Nodes");
	ImGui::Separator();

	ImGui::Text("CompositeNode");
	// 追加できるノード一覧
	if (ImGui::Button("Sequence")) {
		nodes_.emplace_back(CreateNode(BTNodeType::Sequence));
	}
	if (ImGui::Button("Selector")) {
		nodes_.emplace_back(CreateNode(BTNodeType::Selector));
	}
	if (ImGui::Button("RandomSelector")) {
		nodes_.emplace_back(CreateNode(BTNodeType::RandomSelector));
	}
	if (ImGui::Button("WeightSelector")) {
		nodes_.emplace_back(CreateNode(BTNodeType::WeightSelector));
	}
	ImGui::Separator();
	ImGui::Text("DecoratorNode");
	if (ImGui::Button("Inverter")) {
		nodes_.emplace_back(CreateNode(BTNodeType::Inverter));
	}
	if (ImGui::Button("Repeat")) {
		nodes_.emplace_back(CreateNode(BTNodeType::Repeat));
	}
	if (ImGui::Button("Cooldown")) {
		nodes_.emplace_back(CreateNode(BTNodeType::Cooldown));
	}
	if (ImGui::Button("BlackboardCondition")) {
		nodes_.emplace_back(CreateNode(BTNodeType::BlackboardCondition));
	}
	ImGui::Separator();
	ImGui::Text("LeafNode");

	if (ImGui::Button("Action")) {
		nodes_.emplace_back(CreateNode(BTNodeType::Action));
	}
	if (ImGui::Button("SubTree")) {
		nodes_.emplace_back(CreateNode(BTNodeType::SubTree));
	}


	if (editorMode_ == BTEditorMode::Debug) {
		ImGui::EndDisabled();
	};
}


void BTEditor::DrawToolButtons() {
	if (editorMode_ == BTEditorMode::Debug) {
		ImGui::BeginDisabled();
	};

	assert(btFile_ != nullptr && "BTEditorのFileDataが未設定です");
	if (ImGui::Button("SaveJson")) {
		SaveToJson(btFile_->GetFilePath());
	}

	if (ImGui::Button("LoadFromJson")) {
		LoadFromJson(btFile_->GetFilePath());
	}


	if (editorMode_ == BTEditorMode::Debug) {
		ImGui::EndDisabled();
	};

	if (editorMode_ == BTEditorMode::Debug) {
		if (ImGui::Button("End : MonitorMode")) {
			EndDebugMode();
		}
	}

}


void  BTEditor::deleteNode() {
	if (editorMode_ == BTEditorMode::Debug) return;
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
				//選択中のノードがすべて入る
				std::vector<int> selectedNodes;
				selectedNodes.resize(ImNodes::NumSelectedNodes());
				bool isRightClickNodeClear = false;
				if (!selectedNodes.empty()) {
					ImNodes::GetSelectedNodes(selectedNodes.data());
					for (int selectedId : selectedNodes) {
						if (nodes_.front()->nodeId == selectedId) continue;
						//消すノードのLinkをクリア
						CleanUpLinks(selectedId);
						//ノードを精査して一致者を削除
						nodes_.erase(
							std::remove_if(nodes_.begin(), nodes_.end(),
								[selectedId](const std::unique_ptr<EditorNode>& node) {
							return node->nodeId == selectedId;
						}),
							nodes_.end()
						);

						if (rightClickedNodeId_ == selectedId) {
							isRightClickNodeClear = true;
						}
					}
				}

				if (!isRightClickNodeClear) {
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
			}

			ImGui::EndPopup();
		}
	}
}



void BTEditor::AddLink(int startPinId, int endPinId) {
	if (editorMode_ == BTEditorMode::Debug) return;
	EditorLink link;
	link.linkId = linkIdGenerator_.Generate();
	link.startPinId = startPinId;
	link.endPinId = endPinId;
	links_.emplace_back(link);

}

void BTEditor::RemoveLink(int linkId) {
	if (editorMode_ == BTEditorMode::Debug) return;
	links_.erase(
		std::remove_if(links_.begin(), links_.end(),
			[linkId](const EditorLink& link) {
		return link.linkId == linkId;
	}),
		links_.end()
	);
}

void BTEditor::CleanUpLinks(int deletedNodeId) {
	EditorNode* deletedNode = nullptr;
	for (std::unique_ptr<EditorNode>& node : nodes_) {
		if (node->nodeId == deletedNodeId) {
			deletedNode = node.get();
			break;
		}
	}

	if (deletedNode == nullptr) {
		return;
	}

	std::vector<int> pins;
	deletedNode->CollectPins(pins);


	// 削除されたノードに関連するLinkを全部消す
	links_.erase(
		std::remove_if(links_.begin(), links_.end(),
			[pins, this](const EditorLink& link) {
		for (int pin : pins) {
			if (link.startPinId == pin) {
				return true;
			}

			if (link.endPinId == pin) {
				return true;
			}
		}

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


void BTEditor::SaveToJson(const std::string& filePath) {
	// フォルダが存在しない場合は作成
	std::filesystem::path path(filePath);
	std::filesystem::create_directories(path.parent_path());

	nlohmann::json output;
	nlohmann::json root = SerializeNode(nodes_.front().get());

	// Linkを別途保存
	nlohmann::json links = nlohmann::json::array();
	for (EditorLink& link : links_) {
		nlohmann::json linkJson;
		linkJson["linkId"] = link.linkId;
		linkJson["startPinId"] = link.startPinId;
		linkJson["endPinId"] = link.endPinId;
		links.emplace_back(linkJson);
	}

	output["tree"] = root;
	output["links"] = links;

	// 未接続ノードの警告
	// 忘れなければ実装

	// ファイルに書き出し
	std::ofstream file(filePath);
	if (!file.is_open()) {
		Logger::Log("SaveToJson: Failed to open file\n");
		return;
	}

	file << output.dump(4);
	file.close();

	Logger::Log("BTEditor::SaveToJson: Success\n");
}


nlohmann::json BTEditor::SerializeNode(EditorNode* node) {

	nlohmann::json json;
	json["type"] = node->GetType();

	//復元用の位置を持っておく
	ImVec2 pos = ImNodes::GetNodeGridSpacePos(node->nodeId);
	json["posX"] = pos.x;
	json["posY"] = pos.y;

	// 固有データを書き出す
	node->SerializeExtra(json);

	RootEditorNode* root = dynamic_cast<RootEditorNode*>(node);
	if (root) {
		EditorNode* child = FindChildNode(root->outputPinId);
		if (child) {
			json["child"] = SerializeNode(child);
		}
	}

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

void BTEditor::LoadFromJson(const std::string& filePath) {
	std::ifstream file(filePath);
	if (!file.is_open()) {
		Logger::Log("LoadFromJson: Failed to open file\n");
		return;
	}

	nlohmann::json json;
	file >> json;
	file.close();

	// クリア
	nodes_.clear();
	links_.clear();
	nodeIdGenerator_ = IdGenerator();
	pinIdGenerator_ = IdGenerator();
	linkIdGenerator_ = IdGenerator();

	std::unique_ptr<RootEditorNode> root =
		std::make_unique<RootEditorNode>(GetGenerators());
	RootEditorNode* rootPtr = root.get();
	nodes_.emplace_back(std::move(root));
	ImNodes::SetNodeGridSpacePos(rootPtr->nodeId,
		ImVec2(json["tree"].value("posX", 0.0f), json["tree"].value("posY", 0.0f)));

	// Rootから再帰的に生成
	if (json["tree"].contains("child")) {
		DeserializeNode(json["tree"]["child"], rootPtr->outputPinId);
	}


	Logger::Log("BTEditor::LoadFromJson: Success\n");
}

EditorNode* BTEditor::DeserializeNode(const nlohmann::json& json, int parentOutputPinId) {
	BTNodeType type = StringToBTNodeType(json["type"]);


	std::unique_ptr<EditorNode> node = CreateNode(type);
	if (!node) { return nullptr; };

	//jsonからnodeの固有のデータを復元
	node->DeserializeExtra(json);

	EditorLink link;
	link.linkId = linkIdGenerator_.Generate();
	link.startPinId = parentOutputPinId;
	link.endPinId = node->inputPinId;
	links_.emplace_back(link);


	EditorNode* ptr = node.get();
	nodes_.emplace_back(std::move(node));

	ImNodes::SetNodeGridSpacePos(ptr->nodeId,
		ImVec2(json.value("posX", 0.0f), json.value("posY", 0.0f)));


	// Decorator系
	DecoratorEditorNode* decorator = dynamic_cast<DecoratorEditorNode*>(ptr);
	if (decorator && json.contains("child")) {
		DeserializeNode(json["child"], decorator->outputPinId);
	}

	CompositeEditorNode* composite = dynamic_cast<CompositeEditorNode*>(ptr);
	if (composite && json.contains("children")) {
		for (const nlohmann::json& childJson : json["children"]) {
			// OutputPinを1つ追加して子と繋ぐ
			int outPinId = pinIdGenerator_.Generate();
			composite->outputPins.back().pinId = outPinId;
			DeserializeNode(childJson, outPinId);

			// 次の子のためにOutputPinを追加
			if (&childJson != &json["children"].back()) {
				CompositeEditorNode::CompositeOutputPin pin;
				pin.pinId = pinIdGenerator_.Generate();
				composite->outputPins.emplace_back(pin);
			}
		}
	}



	return ptr;
}

void BTEditor::StartDebugMode(BTComponent* target) {
	ImNodes::EditorContextSet(imnodesContext_);
	assert(btFile_ != nullptr && "BTEditorのFileDataが未設定です");
	SaveToJson(btFile_->GetFilePath()); // 必ずSave
	LoadFromJson(btFile_->GetFilePath());
	target->LoadBT(btFile_->GetFilePath()); // 必ずLoad
	DistributeIds(target); // ID配布
	debugTarget_ = target;
	editorMode_ = BTEditorMode::Debug;

	// 破棄時のコールバックをセット
	target->SetOnDestroy([this]() {
		EndDebugMode();
	});
}

void BTEditor::EndDebugMode() {
	editorMode_ = BTEditorMode::Edit;
	debugTarget_ = nullptr;
}


void BTEditor::DistributeIds(BTComponent* target) {
	RootEditorNode* editorRoot = dynamic_cast<RootEditorNode*>(nodes_.front().get());
	BTNode* btRootChild = dynamic_cast<RootNode*>(target->GetRootNode())->GetChild();
	EditorNode* editorRootChild = FindChildNode(editorRoot->outputPinId);

	// Rootのid_を配布
	target->GetRootNode()->SetId(editorRoot->nodeId);

	// 子から再帰的に配布
	DistributeIdsRecursive(btRootChild, editorRootChild);
}

void BTEditor::DistributeIdsRecursive(BTNode* btNode, EditorNode* editorNode) {
	if (!btNode || !editorNode) return;

	// BTNodeにEditorNodeのnodeIdを配布
	btNode->SetId(editorNode->nodeId);

	// Composite系
	CompositeEditorNode* composite = dynamic_cast<CompositeEditorNode*>(editorNode);
	CompositeNode* compositebt = dynamic_cast<CompositeNode*>(btNode);
	if (composite && compositebt) {
		for (int i = 0; i < composite->outputPins.size(); i++) {
			EditorNode* childEditor = FindChildNode(composite->outputPins[i].pinId);
			BTNode* childBT = compositebt->GetChild(i);
			DistributeIdsRecursive(childBT, childEditor);
		}
	}

	// Decorator系
	DecoratorEditorNode* decorator = dynamic_cast<DecoratorEditorNode*>(editorNode);
	DecoratorNode* modifierBT = dynamic_cast<DecoratorNode*>(btNode);
	if (decorator && modifierBT) {
		EditorNode* childEditor = FindChildNode(decorator->outputPinId);
		BTNode* childBT = modifierBT->GetChild();
		DistributeIdsRecursive(childBT, childEditor);
	}
}



std::vector<EditorNode*> BTEditor::GetPathToRoot(EditorNode* targetNode) {
	std::vector<EditorNode*> path;
	EditorNode* current = targetNode;

	while (current != nullptr) {
		path.emplace_back(current);

		// このノードのinputPinに繋がってるLinkを探す
		EditorLink* incomingLink = nullptr;
		for (EditorLink& link : links_) {
			if (link.endPinId == current->inputPinId) {
				incomingLink = &link;
				break;
			}
		}

		if (!incomingLink) break; // Rootに達した
		current = FindNodeByPinId(incomingLink->startPinId);
	}

	return path;
}

void BTEditor::UpdateDebugRunning(BTNode* runningNode) {
	// RunningNodeのEditorNodeを探す
	EditorNode* runningEditorNode = nullptr;
	for (std::unique_ptr<EditorNode>& node : nodes_) {
		if (node->nodeId == runningNode->GetId()) {
			runningEditorNode = node.get();
			break;
		}
	}

	if (!runningEditorNode) { UpdateEditNode(); return; }

	// パスを取得してhighlightIdsを構築
	std::vector<EditorNode*> path = GetPathToRoot(runningEditorNode);
	std::unordered_set<int> highlightIds;
	for (EditorNode* node : path) {
		highlightIds.insert(node->nodeId);
	}

	DrawNodes(highlightIds, IM_COL32(255, 128, 0, 255)); // オレンジ
	DrawLinks(highlightIds, IM_COL32(255, 128, 0, 255));
}

void BTEditor::UpdateDebugNormal() {
	// SuccessノードのidをhighlightIdsに追加
	std::unordered_set<int> highlightIds;
	for (std::unique_ptr<EditorNode>& node : nodes_) {
		BTNode* btNode = debugTarget_->FindNodeById(node->nodeId);
		if (btNode && btNode->GetLastState() == NodeState::Success) {
			highlightIds.insert(node->nodeId);
		}
	}

	DrawNodes(highlightIds, IM_COL32(0, 255, 0, 255)); // 緑
	DrawLinks(highlightIds, IM_COL32(0, 255, 0, 255));
}

// ハイライトするnodeIdのセットと色を渡す
void BTEditor::DrawNodes(const std::unordered_set<int>& highlightIds, ImU32 color) {
	for (std::unique_ptr<EditorNode>& node : nodes_) {
		if (highlightIds.count(node->nodeId)) {
			ImNodes::PushColorStyle(ImNodesCol_NodeBackground, IM_COL32(255, 128, 0, 255));
			ImNodes::PushColorStyle(ImNodesCol_NodeBackgroundHovered, IM_COL32(255, 128, 0, 255));
			ImNodes::PushColorStyle(ImNodesCol_NodeBackgroundSelected, IM_COL32(255, 128, 0, 255));
			node->Update();
			ImNodes::PopColorStyle();
			ImNodes::PopColorStyle();
			ImNodes::PopColorStyle();
		} else {
			node->Update();
		}
	}
}

void BTEditor::DrawLinks(const std::unordered_set<int>& highlightIds, ImU32 color) {
	color = color;
	for (EditorLink& link : links_) {
		EditorNode* endNode = FindNodeByPinId(link.endPinId);
		if (endNode && highlightIds.count(endNode->nodeId)) {
			ImNodes::PushColorStyle(ImNodesCol_Link, IM_COL32(255, 128, 0, 255));
			ImNodes::Link(link.linkId, link.startPinId, link.endPinId);
			ImNodes::PopColorStyle();
		} else {
			ImNodes::Link(link.linkId, link.startPinId, link.endPinId);
		}
	}
}


} // namespace NemoEngine

#endif // USE_IMGUI
