#pragma once
#include <NemoEngine/AI/Blackboard/Blackboard.h>
#include <memory>
#include <cstdint>
namespace NemoEngine {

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
	NodeState Tick(BTContext& context) {
		NodeState result = TickImpl(context); // 実際の処理
		nodeResult_ = result;
		return result;
	}

	void ResetLastState() {
		nodeResult_ = NodeState::Idle;
	}

	virtual NodeState TickImpl(BTContext& context) = 0;
	void SetId(NodeID id) { id_ = id; }
	NodeID GetId() const { return id_; }
	void SetLastState(NodeState state) { nodeResult_ = state; }
	NodeState GetLastState() const { return nodeResult_; }

	virtual ~BTNode() = default;
protected:

	NodeState nodeResult_ = NodeState::Idle; // ノードの状態
	NodeID id_;
};
 
//ルートノード
class RootNode : public BTNode {
public:
	NodeState TickImpl(BTContext& context) override;

	void SetChild(std::unique_ptr<BTNode> child) { child_ = std::move(child); };
	BTNode* GetChild() { return child_.get(); };

protected:
	std::unique_ptr<BTNode> child_;

};

} // namespace NemoEngine