#include "BTNode.h"

NodeState RootNode::TickImpl(BTContext& context) {
	if (child_ == nullptr) { return NodeState::Failure; }
	return child_->Tick(context);
}