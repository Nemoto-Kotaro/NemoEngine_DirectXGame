#pragma once
#include "Engine/NemoEngine.h"
#include "Engine/AI/BehaviorTree/BehaviorTree.h"
#include "Engine/Logger/Logger.h"

class Enemy {

private:


	Transform2D transform_ = { {100.0f,100.0f},0.0f,{50.0f,50.0f} };
	Texture texture = NemoEngine::TextureLoad("resources/Textures/samurai.png");
	Sprite sprite_;

	Camera* camera_;
public:
	Enemy() : btComponent_(&blackboard_) {
		RegisterActions();
		btComponent_.LoadBT(NemoEngine::GetBehaviorTreeRegisterFilePath("Enemy"));
	}

	void Initialize(Camera* camera);

	void Update();

	void Draw();

	bool isEnemyNear_ = true;


	BTComponent* GetBehaviorTree() { return &btComponent_; };
private:

	//アクションの登録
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