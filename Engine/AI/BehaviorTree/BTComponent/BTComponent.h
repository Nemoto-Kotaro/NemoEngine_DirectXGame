#pragma once
#include "Engine/AI/BehaviorTree/BTNode/BTNode.h"
#include "Engine/AI/Blackboard/Blackboard.h"
#include <functional>
#include <nlohmann/json.hpp>
#include <unordered_map>


class BTContext {
public:
	//初期化リスト
	BTContext(Blackboard* blackboard) :
		blackboard_(blackboard) {
	}

	Blackboard* GetBlackboard() const { return blackboard_; }
	void SetRunningNode(BTNode* node) { runningNode_ = node; };
	void ClearRunningNode() { runningNode_ = nullptr; };
	BTNode* GetRunningNode() const { return runningNode_; }

private:
	Blackboard* blackboard_;
	BTNode* runningNode_ = nullptr;
};



class BTComponent {
public:
	BTComponent(Blackboard* blackboard) :
		context_(blackboard) {
	}

	void SetRoot(std::unique_ptr<BTNode> root) {
		root_ = std::move(root);
	}

	// アクションを名前テーブルに登録
	void RegisterAction(const std::string& name, std::function<NodeState()> action) {
		actionTable_[name] = action;
	}

	std::unordered_map<std::string, std::function<NodeState()>>& GetActionTable() {
		return actionTable_;
	}

	void LoadBT(const std::string& filePath);

	void Tick() {
		if (root_ == nullptr) return;

		// Runningノードがあれば直行
		BTNode* runningNode = context_.GetRunningNode();
		if (runningNode != nullptr) {
			NodeState state = runningNode->Tick(context_);
			if (state != NodeState::Running) {
				context_.ClearRunningNode();
			}
			return;
		}

		root_->Tick(context_);
	}

	void ForceAbort() {
		context_.ClearRunningNode();
	}

private:
	std::unique_ptr<BTNode> root_;
	BTContext context_;
	std::unordered_map<std::string, std::function<NodeState()>> actionTable_;
};



std::unique_ptr<BTNode> BehaviorLoad(const std::string& filePath, std::unordered_map<std::string, std::function<NodeState()>>& actionTable);
std::unique_ptr<BTNode> BuildNode(const nlohmann::json& json, std::unordered_map<std::string, std::function<NodeState()>>& actionTable);
