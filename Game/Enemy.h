#pragma once
#include "Engine/AI/BehaviorTree/BehaviorTree.h"
#include "Engine/Logger/Logger.h"

class Enemy {
public:
	Enemy() : btComponent_(&blackboard_) {
		RegisterActions();
		btComponent_.LoadBT(NemoEngine::GetBehaviorTreeRegisterFilePath("Enemy"));
	}

	void Update() {
		// Blackboardに状態を書く
		blackboard_.SetValue("EnemyNear", isEnemyNear_);

		// BTを実行
		btComponent_.Tick();
	}

	BTComponent* GetBehaviorTree() { return &btComponent_; };

	bool isEnemyNear_ = true;
private:

	void RegisterActions() {
		btComponent_.RegisterAction("Attack", [this]() -> NodeState { return Attack(); });
		btComponent_.RegisterAction("Idle", [this]() -> NodeState { return Idle(); });
	}



	// アクション
	float countAttack = 0.0f;
	NodeState Attack() {
		if (countAttack < 0.5f) {
			countAttack += NemoEngine::GetDeltaTime();
			return NodeState::Running;
		}

		countAttack = 0.0f;
		Logger::Log("Attack!");
		return NodeState::Success;
	}


	float countIdle = 0.0f;
	NodeState Idle() {
		if (countIdle < 0.5f) {
			countIdle += NemoEngine::GetDeltaTime();
			return NodeState::Running;
		}

		countIdle = 0.0f;
		Logger::Log("Idle");
		return NodeState::Success;
	}



	Blackboard blackboard_;
	BTComponent btComponent_;
};