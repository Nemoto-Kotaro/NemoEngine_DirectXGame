#include <NemoEngine/AI/BehaviorTree/BTComponent/BTComponent.h>
#include <NemoEngine/AI/BehaviorTree/BehaviorTree.h>
#include <NemoEngine/AI/BehaviorTree/BTNode/BTNodeType.h>
#include <NemoEngine/Core/Logger/Logger.h>
#include <string>
#include <memory>
#include <cassert>
#include <fstream>
namespace NemoEngine {

using json = nlohmann::json;

BTComponent::~BTComponent() {
	if (onDestroy_) onDestroy_();
}

void BTComponent::Tick() {
	if (root_ == nullptr) return;
	ResetAllLastStates(root_.get());

	BTNode* runningNode = context_.GetRunningNode();
	NodeState state;

	if (runningNode != nullptr) {
		usedRunningShortcut_ = true;
		prevRunningNode_ = runningNode; // 保持
		state = runningNode->Tick(context_);
		if (state != NodeState::Running) {
			context_.ClearRunningNode();
		}
	} else {
		usedRunningShortcut_ = false;
		state = root_->Tick(context_);
	}
}

void BTComponent::LoadBT(const std::string& filePath) {
	context_.ClearRunningNode();
	std::unique_ptr<BTNode> root = BehaviorLoad(filePath, actionTable_);

	std::unique_ptr<RootNode> rootNode = std::make_unique<RootNode>();
	rootNode->SetChild(std::move(root));
	SetRoot(std::move(rootNode));
}



//jsonを読み込むLoader
std::unique_ptr<BTNode> BehaviorLoad(const std::string& filePath,
	std::unordered_map<std::string, std::function<NodeState()>>& actionTable) {
	std::ifstream file(filePath);
	if (!file.is_open()) {
		Logger::Log("BehaviorTree was not found");
		return nullptr;
	}

	nlohmann::json json;
	file >> json;

	if (json.contains("tree")) {
		if (json["tree"].contains("child")) {
			Logger::Log("has child");
			return BuildNode(json["tree"]["child"], actionTable);
		}
	}

	Logger::Log("BT Root has no tree or child.\n");
	return nullptr;
}


//ノードを生成。再帰的に行う
std::unique_ptr<BTNode> BuildNode(const nlohmann::json& json,
	std::unordered_map<std::string, std::function<NodeState()>>& actionTable) {

	if (!json.is_object()) {
		Logger::Log("BuildNode: json is not object.\n");
		return nullptr;
	}

	if (!json.contains("type")) {
		Logger::Log("BuildNode: type not found.\n");
		return nullptr;
	}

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
		int repeatCount = json.value("repeatCount", 1);
		std::unique_ptr<RepeatNode> node = std::make_unique<RepeatNode>(repeatCount);
		node->SetChild(BuildNode(json["child"], actionTable));
		return node;
	}

	if (type == BTNodeType::Cooldown) {
		float cooldownTime = json.value("cooldownTime", 1.0f);
		std::unique_ptr<CooldownNode> node = std::make_unique<CooldownNode>(cooldownTime);
		node->SetChild(BuildNode(json["child"], actionTable));
		return node;
	}

	if (type == BTNodeType::BlackboardCondition) {
		std::string key = json.value("key", "");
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
		std::string path = json.value("path", "");
		std::unique_ptr<BTNode> subRoot = BehaviorLoad(path, actionTable);
		if (!subRoot) {
			Logger::Log("Failed to load subtree.\n");
			return nullptr;
		}

		return std::make_unique<SubTreeNode>(std::move(subRoot));
	}

	if (type == BTNodeType::Action) {
		std::string id = json.value("id", "");
		if (actionTable.find(id) == actionTable.end()) {
			Logger::Log("Action not found in actionTable");
			return std::make_unique<ActionNode>(id, nullptr);
		}
		return std::make_unique<ActionNode>(id, actionTable[id]);
	}

	return nullptr;
}


BTNode* BTComponent::FindNodeById(NodeID id) {
	return FindNodeByIdRecursive(root_.get(), id);
}

BTNode* BTComponent::FindNodeByIdRecursive(BTNode* node, NodeID id) {
	if (!node) return nullptr;
	if (node->GetId() == id) return node;

	// RootNode系
	RootNode* root = dynamic_cast<RootNode*>(node);
	if (root) {
		return FindNodeByIdRecursive(root->GetChild(), id);
	}


	CompositeNode* composite = dynamic_cast<CompositeNode*>(node);
	if (composite) {
		for (uint32_t i = 0; i < composite->GetChildCount(); i++) {
			BTNode* found = FindNodeByIdRecursive(composite->GetChild(i), id);
			if (found) return found;
		}
	}

	DecoratorNode* modifier = dynamic_cast<DecoratorNode*>(node);
	if (modifier) {
		return FindNodeByIdRecursive(modifier->GetChild(), id);
	}

	return nullptr;
}

void BTComponent::ResetAllLastStates(BTNode* node) {
	if (!node) return;
	node->ResetLastState();

	RootNode* root = dynamic_cast<RootNode*>(node);
	if (root) ResetAllLastStates(root->GetChild());

	CompositeNode* composite = dynamic_cast<CompositeNode*>(node);
	if (composite) {
		for (uint32_t i = 0; i < composite->GetChildCount(); i++) {
			ResetAllLastStates(composite->GetChild(i));
		}
	}

	DecoratorNode* decorator = dynamic_cast<DecoratorNode*>(node);
	if (decorator) ResetAllLastStates(decorator->GetChild());
}

} // namespace NemoEngine
