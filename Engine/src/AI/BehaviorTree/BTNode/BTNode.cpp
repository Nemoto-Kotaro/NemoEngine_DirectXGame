#include <NemoEngine/AI/BehaviorTree/BTNode/BTNode.h>

namespace NemoEngine {

NodeState RootNode::TickImpl(BTContext& context) {
	if (child_ == nullptr) { return NodeState::Failure; }
	return child_->Tick(context);
}

} // namespace NemoEngine