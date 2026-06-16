#pragma once
#include "Engine/NemoEngine.h"
#include "Engine/AI/BehaviorTree/BehaviorTree.h"
#include "Engine/Logger/Logger.h"

class Enemy {

private:
	Vector2 size_ = { 100.0f,100.0f };


	Transform2D transform_ = { {size_.x,size_.y},0.0f,{1050.0f,100.0f} };
	Texture attackTexture = NemoEngine::TextureLoad("resources/Textures/samurai.png");
	Texture shotTexture = NemoEngine::TextureLoad("resources/Textures/gun.png");
	Texture idleTexture = NemoEngine::TextureLoad("resources/Textures/taka.png");
	Sprite sprite_;

	Camera* camera_;
public:
	Enemy() : btComponent_(&blackboard_) {
		RegisterActions();
		btComponent_.LoadBT(NemoEngine::GetBehaviorTreeRegisterFilePath("Enemy"));
	}

	void Initialize(Camera* camera);

	void Update(float posX);

	void Draw();

	bool isNear_ = true;
	bool isShotRange = false;


	BTComponent* GetBehaviorTree() { return &btComponent_; };
private:

	//アクションの登録
	void RegisterActions() {
		btComponent_.RegisterAction("Attack", [this]() -> NodeState { return Attack(); });
		btComponent_.RegisterAction("Idle", [this]() -> NodeState { return Idle(); });
		btComponent_.RegisterAction("Shot", [this]() -> NodeState { return Shot(); });
	}

	float countShot = 0.0f;
	NodeState Shot();

	// アクション
	float countAttack = 0.0f;
	NodeState Attack();


	NodeState Idle();



	Blackboard blackboard_;
	BTComponent btComponent_;
};