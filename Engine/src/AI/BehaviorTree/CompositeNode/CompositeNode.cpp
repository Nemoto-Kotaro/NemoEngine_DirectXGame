#include <NemoEngine/AI/BehaviorTree/CompositeNode/CompositeNode.h>
#include <NemoEngine/NemoEngine.h>


///==============================
/// シーケンスノード
///==============================

namespace NemoEngine {

NodeState SequenceNode::TickImpl(BTContext& context) {
	for (WeightedChild& child : children_) {
		if (!child.node) {
			Logger::Log("SequenceNode child is nullptr.\n");
			return NodeState::Failure;
		}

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

NodeState SelectorNode::TickImpl(BTContext& context) {
	for (WeightedChild& child : children_) {
		if (!child.node) {
			Logger::Log("SelectorNode child is nullptr.\n");
			return NodeState::Failure;
		}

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

NodeState RandomSelectorNode::TickImpl(BTContext& context) {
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
			if (!child.node) {
				Logger::Log("RandomSelectorNode child is nullptr.\n");
				return NodeState::Failure;
			}

			return child.node->Tick(context);
		}
	}

	return NodeState::Failure;
}


///==============================
/// ウェイトセレクターノード
///==============================


NodeState WeightSelectorNode:: TickImpl(BTContext& context){
	// Blackboardから重みを更新(使ってないならしない)
	for (WeightedChild& child : children_) {
		if (!child.blackboardKey.empty()) {
			child.weight = context.GetBlackboard()->GetValue<float>(child.blackboardKey);
		}
	}

	//ソートするために移す。実体は並び変えられれないので。
	std::vector<WeightedChild*> sorted;
	for (WeightedChild& child : children_) {
		sorted.emplace_back(&child);
	}

	// weightでソート
	std::sort(sorted.begin(), sorted.end(),
		[](const WeightedChild* a, const WeightedChild* b) {
		return a->weight > b->weight; // 降順
	});


	for (WeightedChild* child : sorted) {
		if (!child->node) {
			Logger::Log("WeightSelectorNode child is nullptr.\n");
			return NodeState::Failure;
		}

		NodeState state = child->node->Tick(context);
		if (state == NodeState::Running) return NodeState::Running;
		if (state == NodeState::Success) return NodeState::Success;
	}

	return NodeState::Failure;
}

} // namespace NemoEngine