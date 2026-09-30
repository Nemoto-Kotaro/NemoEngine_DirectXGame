#include <NemoEngine/AI/BehaviorTree/LeafNode/LeafNode.h>
#include <NemoEngine/AI/BehaviorTree/BTComponent/BTComponent.h>

namespace NemoEngine {

NodeState ActionNode::TickImpl(BTContext& context){
    if (!IsValid()) {
        return NodeState::Failure;
    }

    NodeState state = action_();

    if (state == NodeState::Running) {
        context.SetRunningNode(this);
    } else {
        context.ClearRunningNode();
    }

    return state;
}



NodeState SubTreeNode::TickImpl(BTContext& context) {
    if (root_ == nullptr) { return NodeState::Failure; }
    return root_->Tick(context);
}

} // namespace NemoEngine