#include "CompositeNode.h"
#include "Engine/NemoEngine.h"



///==============================
/// シーケンスノード
///==============================

NodeState SequenceNode::Tick(BTContext& context) {
	for (WeightedChild& child : children_) {
		NodeState state = child.node->Tick(context);

		if (state == NodeState::Running) {
			return NodeState::Running;
		}


		if (state == NodeState::Failure) {
			return NodeState::Failure;
		}
	}

	return NodeState::Success;
}


///==============================
/// セレクターノード
///==============================

NodeState SelectorNode::Tick(BTContext& context) {
	for (WeightedChild& child : children_) {
		NodeState state = child.node->Tick(context);

		if (state == NodeState::Running) {
			return NodeState::Running;
		}

		if (state == NodeState::Success) {
			return NodeState::Success;
		}
	}
	return NodeState::Failure;
}



///==============================
/// ランダムセレクターノード
///==============================

NodeState RandomSelectorNode::Tick(BTContext& context) {
	// Blackboardからweightを更新
	for (WeightedChild& child : children_) {
		//""の場合は飛ばす
		if (!child.blackboardKey.empty()) {
			child.weight = context.GetBlackboard()->GetValue<float>(child.blackboardKey);
		}
	}

	float total = 0.0f;
	for (WeightedChild& child : children_) {
		total += child.weight;
	}

	if (total <= 0.0f) return NodeState::Failure;

	float random = NemoEngine::Random(0.0f, total);

	float cumulative = 0.0f;
	for (WeightedChild& child : children_) {
		cumulative += child.weight;
		if (random <= cumulative) {
			return child.node->Tick(context);
		}
	}

	return NodeState::Failure;
}