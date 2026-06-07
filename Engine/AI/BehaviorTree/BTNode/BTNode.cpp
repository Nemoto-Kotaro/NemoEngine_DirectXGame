#include "BTNode.h"

NodeState RootNode::Tick(BTContext& context) {
	if (child_ == nullptr) { return NodeState::Failure; }
	return child_->Tick(context);
}