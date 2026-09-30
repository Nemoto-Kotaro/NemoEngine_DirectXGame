#pragma once
#pragma once
#include <NemoEngine/AI/BehaviorTree/BTNode/BTNode.h>
#include <functional>
#include <string>
namespace NemoEngine {

class BTContext;

class LeafNode : public BTNode {
	//子供を持たない。のでまあなんもない
};

//アクションノード
class ActionNode : public LeafNode {
public:
	ActionNode(const std::string& actionName, std::function<NodeState()> action) :
		actionName_(actionName),
		action_(action) {
	}


	NodeState TickImpl(BTContext& context) override;

	const std::string& GetActionName() const { return actionName_; }
	bool IsValid() const { return action_ != nullptr; }

private:
	std::string actionName_;
	std::function<NodeState()> action_;
};



//リーフから別のツリーにつながる。
class SubTreeNode : public LeafNode {
public:
	SubTreeNode(std::unique_ptr<BTNode> root) :
		root_(std::move(root)) {
	}

	NodeState TickImpl(BTContext& context) override;

private:
	std::unique_ptr<BTNode> root_;
};

} // namespace NemoEngine