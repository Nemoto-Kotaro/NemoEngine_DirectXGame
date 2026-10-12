#include <NemoEngine/AI/BehaviorTree/DecoratorNode/DecoratorNode.h>
#include <NemoEngine/AI/BehaviorTree/BTComponent/BTComponent.h>
#include <NemoEngine/NemoEngine.h>

//=============インバーターノード=============
namespace NemoEngine {

NodeState InverterNode::TickImpl(BTContext& context) {
	if (!child_) {
		Logger::Log("InverterNode child is nullptr.\n");
		return NodeState::Failure;
	}

	NodeState state = child_->Tick(context);

	if (state == NodeState::Success) { return NodeState::Failure; };
	if (state == NodeState::Failure) { return NodeState::Success; };
	return NodeState::Running;
}



//===========リピートノード===============
NodeState RepeatNode::TickImpl(BTContext& context) {
	while (currentCount_ < repeatCount_) {
		if (!child_) {
			Logger::Log("RepeatNode child is nullptr.\n");
			return NodeState::Failure;
		}

		NodeState state = child_->Tick(context);

		if (state == NodeState::Running) return NodeState::Running;
		if (state == NodeState::Failure) return NodeState::Failure;

		currentCount_++;
	}
	currentCount_ = 0;
	return NodeState::Success;
}


//=============クールダウンノード=============


NodeState CooldownNode::TickImpl(BTContext& context) {

	if (nextTime_ > NemoEngine::GetTotalTime()) {
		return NodeState::Failure;
	}

	if (!child_) {
		Logger::Log("CooldownNode child is nullptr.\n");
		return NodeState::Failure;
	}

	NodeState state = child_->Tick(context);

	if (state == NodeState::Success) {
		nextTime_ = NemoEngine::GetTotalTime() + cooldownTime_;
	}

	return state;
}



//=============ブラックボード判断ノード=============


NodeState BlackboardConditionNode::TickImpl(BTContext& context) {
	Blackboard* bb = context.GetBlackboard();

	// 条件を満たさなければFailure
	if (!condition_(bb)) {
		return NodeState::Failure;
	}

	if (!child_) {
		Logger::Log("BlackboardConditionNode child is nullptr.\n");
		return NodeState::Failure;
	}

	return child_->Tick(context);
}





} // namespace NemoEngine