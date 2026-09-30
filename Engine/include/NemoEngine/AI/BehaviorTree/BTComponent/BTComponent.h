#pragma once
#include <NemoEngine/AI/BehaviorTree/BTNode/BTNode.h>
#include <NemoEngine/AI/Blackboard/Blackboard.h>
#include <functional>
#include <nlohmann/json.hpp>
#include <unordered_map>


namespace NemoEngine {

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

	~BTComponent();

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

	void Tick();

	void ForceAbort() {
		context_.ClearRunningNode();
	}

	BTNode* GetRootNode() { return root_.get(); };
	BTNode* GetRunningNode() const {return context_.GetRunningNode();}
	BTNode* GetPrevRunningNode() const { return prevRunningNode_; }
	bool GetUsedRunningShortcut()const { return usedRunningShortcut_; }

	void SetOnDestroy(std::function<void()> callback) {
		onDestroy_ = callback;
	}

	//idのノードのポインタを返す
	BTNode* FindNodeById(NodeID id);


private:
	//再帰的にノードを探す
	BTNode* FindNodeByIdRecursive(BTNode* node, NodeID id);
	void ResetAllLastStates(BTNode* node);


private:
	std::unique_ptr<BTNode> root_;
	BTContext context_;
	std::unordered_map<std::string, std::function<NodeState()>> actionTable_;


	BTNode* prevRunningNode_ = nullptr; // 前フレームのRunningNode

	std::function<void()> onDestroy_ = nullptr;
	bool usedRunningShortcut_ = false;
};



std::unique_ptr<BTNode> BehaviorLoad(const std::string& filePath, std::unordered_map<std::string, std::function<NodeState()>>& actionTable);
std::unique_ptr<BTNode> BuildNode(const nlohmann::json& json, std::unordered_map<std::string, std::function<NodeState()>>& actionTable);


} // namespace NemoEngine