#pragma once
#include "LeafNode/LeafNode.h"
#include "BTComponent/BTComponent.h"
#include "BTNode/BTNode.h"
#include "CompositeNode/CompositeNode.h"
#include "ModifierNode/ModifierNode.h"
#include "../Blackboard/Blackboard.h"
#include <nlohmann/json.hpp>
#include <functional>
#include <unordered_map>


class BTLoader {
public:
	static std::unique_ptr<BTNode> BehaviorLoad(const std::string& filePath, std::unordered_map<std::string, std::function<NodeState()>>& actionTable);
private:
	static std::unique_ptr<BTNode> BuildNode(const nlohmann::json& json, std::unordered_map<std::string, std::function<NodeState()>>& actionTable);
};