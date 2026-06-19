#include "Enemy.h"
#include <algorithm>


void  Enemy::Initialize(Camera* camera) {
	camera_ = camera;
	sprite_.texture_ = idleTexture;
}

void Enemy::Update(float posX) {
	// Blackboardに状態を書く
	isNear_ = transform_.position.x - posX <= 200.0f ? true : false;
	isShotRange = transform_.position.x - posX >= 600.0f ? true : false;

	blackboard_.SetValue("IsNear", isNear_);
	blackboard_.SetValue("isShotRange", isShotRange);

	// BTを実行
	btComponent_.Tick();


	transform_.position.y = std::clamp(transform_.position.y, 200.0f + (size_.x / 2.0f), 720.0f - (size_.x / 2.0f));


}

void Enemy::Draw() {

	NemoEngine::DrawSprite(sprite_, transform_);
}


NodeState Enemy::Shot() {
	sprite_.texture_ = shotTexture;
	if (countShot < 1.0f) {
		countShot += NemoEngine::GetDeltaTime();
		return NodeState::Running;
	}

	countShot = 0.0f;
	Logger::Log("Shot!");
	return NodeState::Success;
}

NodeState Enemy::Attack() {
	sprite_.texture_ = attackTexture;
	if (countAttack < 1.0f) {
		countAttack += NemoEngine::GetDeltaTime();
		return NodeState::Running;
	}

	countAttack = 0.0f;
	Logger::Log("Attack!");
	return NodeState::Success;
}


NodeState Enemy::Idle() {
	sprite_.texture_ = idleTexture;
	return NodeState::Success;
}
