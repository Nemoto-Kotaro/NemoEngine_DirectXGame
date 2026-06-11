#include "ModifierNode.h"
#include "Engine/AI/BehaviorTree/BTComponent/BTComponent.h"
#include "Engine/NemoEngine.h"

//=============インバーターノード=============
NodeState InverterNode::Tick(BTContext& context) {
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
NodeState RepeatNode::Tick(BTContext& context) {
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


NodeState CooldownNode::Tick(BTContext& context) {
	if (!isReady_) {
		elapsedTime_ += NemoEngine::GetDeltaTime();
		if (elapsedTime_ >= cooldownTime_) {
			isReady_ = true;
			elapsedTime_ = 0.0f;
		} else {
			return NodeState::Failure;
		}
	}

	if (!child_) {
		Logger::Log("CooldownNode child is nullptr.\n");
		return NodeState::Failure;
	}

	NodeState state = child_->Tick(context);

	if (state == NodeState::Success) {
		isReady_ = false;
		elapsedTime_ = 0.0f;
	}

	return state;
}



//=============ブラックボード判断ノード=============


NodeState BlackboardConditionNode::Tick(BTContext& context) {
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



