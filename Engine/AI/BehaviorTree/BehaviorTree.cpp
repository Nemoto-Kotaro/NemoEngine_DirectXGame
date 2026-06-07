#include "BehaviorTree.h"
#include "Engine/Logger/Logger.h"
#include <string>
#include <memory>
#include <fstream>
#include <cassert>

using json = nlohmann::json;

std::unique_ptr<BTNode> BTLoader::BehaviorLoad(const std::string& filePath,
	std::unordered_map<std::string, std::function<NodeState()>>& actionTable) {

	// ファイルを開く
	std::ifstream file(filePath);
	if (!file.is_open()) {
		Logger::Log("BehaviorTree was not found");
		assert(false && "BehaviorTree was not found");
		return nullptr;
	}

	nlohmann::json json;
	file >> json;

	return BuildNode(json, actionTable);
}


std::unique_ptr<BTNode> BTLoader::BuildNode(const nlohmann::json& json,
	std::unordered_map<std::string, std::function<NodeState()>>& actionTable) {
	std::string type = json["type"];

	//子ノードは再帰的に中をつくられる。
	if (type == "Sequence") {
		std::unique_ptr<SequenceNode> node = std::make_unique<SequenceNode>();
		for (const nlohmann::json& child : json["children"]) {
			node->AddChild(BuildNode(child, actionTable));
		}
		return node;
	}

	if (type == "Selector") {
		std::unique_ptr<SelectorNode> node = std::make_unique<SelectorNode>();
		for (const nlohmann::json& child : json["children"]) {
			node->AddChild(BuildNode(child, actionTable));
		}
		return node;
	}

	if (type == "RandomSelector") {
		std::unique_ptr<RandomSelectorNode> node = std::make_unique<RandomSelectorNode>();
		for (const nlohmann::json& child : json["children"]) {
			//blackboardを利用しないときは""が送られる。(json内でblackboardを書かなくていい)
			float weight = child.value("weight", 1.0f);
			std::string key = child.value("blackboardKey", "");
			node->AddChild(BuildNode(child, actionTable), weight, key);
		}
		return node;
	}

	if (type == "Inverter") {
		std::unique_ptr<InverterNode> node = std::make_unique<InverterNode>();
		node->SetChild(BuildNode(json["child"], actionTable));
		return node;
	}

	if (type == "Cooldown") {
		float cooldownTime = json["cooldownTime"];
		std::unique_ptr<CooldownNode> node = std::make_unique<CooldownNode>(cooldownTime);
		node->SetChild(BuildNode(json["child"], actionTable));
		return node;
	}

	if (type == "BlackboardCondition") {
		std::string key = json["key"];
		std::unique_ptr<BlackboardConditionNode> node =
			std::make_unique<BlackboardConditionNode>(
				key, [key](Blackboard* bb) -> bool {
			return bb->GetValue<bool>(key);
		}
			);
		node->SetChild(BuildNode(json["child"], actionTable));
		return node;
	}

	//かかれているサブツリーのjsonを読み込む
	if (type == "SubTree") {
		std::string path = json["path"];
		std::unique_ptr<BTNode> subRoot = BehaviorLoad(path, actionTable);
		return std::make_unique<SubTreeNode>(std::move(subRoot));
	}

	//これを呼び出したキャラのアクションが差し込まれる。
	if (type == "Action") {
		std::string id = json["id"];
		if (actionTable.find(id) == actionTable.end()) {
			assert(false && "Action not found in actionTable");
			return std::make_unique<ActionNode>(id, nullptr);
		}
		return std::make_unique<ActionNode>(id, actionTable[id]);
	}

	return nullptr;
}