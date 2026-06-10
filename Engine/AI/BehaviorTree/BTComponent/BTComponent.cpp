#include "BTComponent.h"
#include "Engine/AI/BehaviorTree/BehaviorTree.h"
#include "Engine/AI/BehaviorTree/BTNode/BTNodeType.h"
#include "Engine/Logger/Logger.h"
#include <string>
#include <memory>
#include <cassert>
#include <fstream>
using json = nlohmann::json;

void BTComponent::LoadBT(const std::string& filePath) {
	std::unique_ptr<BTNode> root = BehaviorLoad(filePath, actionTable_);

	std::unique_ptr<RootNode> rootNode = std::make_unique<RootNode>();
	rootNode->SetChild(std::move(root));
	SetRoot(std::move(rootNode));
}



//jsonを読み込むLoa
std::unique_ptr<BTNode> BehaviorLoad(const std::string& filePath,
	std::unordered_map<std::string, std::function<NodeState()>>& actionTable) {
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


//ノードを生成。再帰的に行う
std::unique_ptr<BTNode> BuildNode(const nlohmann::json& json,
    std::unordered_map<std::string, std::function<NodeState()>>& actionTable) {

    BTNodeType type = StringToBTNodeType(json["type"]);

    if (type == BTNodeType::Sequence) {
        std::unique_ptr<SequenceNode> node = std::make_unique<SequenceNode>();
        for (const nlohmann::json& child : json["children"]) {
            node->AddChild(BuildNode(child, actionTable));
        }
        return node;
    }

    if (type == BTNodeType::Selector) {
        std::unique_ptr<SelectorNode> node = std::make_unique<SelectorNode>();
        for (const nlohmann::json& child : json["children"]) {
            node->AddChild(BuildNode(child, actionTable));
        }
        return node;
    }

    if (type == BTNodeType::RandomSelector) {
        std::unique_ptr<RandomSelectorNode> node = std::make_unique<RandomSelectorNode>();
        for (const nlohmann::json& child : json["children"]) {
            float weight = child.value("weight", 1.0f);
            std::string key = child.value("blackboardKey", "");
            node->AddChild(BuildNode(child, actionTable), weight, key);
        }
        return node;
    }

    if (type == BTNodeType::WeightSelector) {
        std::unique_ptr<WeightSelectorNode> node = std::make_unique<WeightSelectorNode>();
        for (const nlohmann::json& child : json["children"]) {
            float weight = child.value("weight", 1.0f);
            std::string key = child.value("blackboardKey", "");
            node->AddChild(BuildNode(child, actionTable), weight, key);
        }
        return node;
    }

    if (type == BTNodeType::Inverter) {
        std::unique_ptr<InverterNode> node = std::make_unique<InverterNode>();
        node->SetChild(BuildNode(json["child"], actionTable));
        return node;
    }

    if (type == BTNodeType::Repeat) {
        int repeatCount = json["repeatCount"];
        std::unique_ptr<RepeatNode> node = std::make_unique<RepeatNode>(repeatCount);
        node->SetChild(BuildNode(json["child"], actionTable));
        return node;
    }

    if (type == BTNodeType::Cooldown) {
        float cooldownTime = json["cooldownTime"];
        std::unique_ptr<CooldownNode> node = std::make_unique<CooldownNode>(cooldownTime);
        node->SetChild(BuildNode(json["child"], actionTable));
        return node;
    }

    if (type == BTNodeType::BlackboardCondition) {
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

    if (type == BTNodeType::SubTree) {
        std::string path = json["path"];
        std::unique_ptr<BTNode> subRoot = BehaviorLoad(path, actionTable);
        return std::make_unique<SubTreeNode>(std::move(subRoot));
    }

    if (type == BTNodeType::Action) {
        std::string id = json["id"];
        if (actionTable.find(id) == actionTable.end()) {
            assert(false && "Action not found in actionTable");
            return std::make_unique<ActionNode>(id, nullptr);
        }
        return std::make_unique<ActionNode>(id, actionTable[id]);
    }

    return nullptr;
}