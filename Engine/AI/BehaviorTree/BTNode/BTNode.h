#pragma once
#include "Engine/AI/Blackboard/Blackboard.h"
#include <memory>
#include <cstdint>
class BTContext;

using NodeID = uint64_t;

enum class NodeState {
	Idle,
	Success,
	Failure,
	Running
};



class BTNode {
public:
	virtual NodeState Tick(BTContext& context) = 0;
	virtual ~BTNode() = default;
protected:

	NodeState nodeResult_ = NodeState::Idle; // ノードの状態
	NodeID id_;
};



//ルートノード
class RootNode : public BTNode {
public:
	NodeState Tick(BTContext& context) override;

	void SetChild(std::unique_ptr<BTNode> child) { child_ = std::move(child); };

protected:
	std::unique_ptr<BTNode> child_;

};