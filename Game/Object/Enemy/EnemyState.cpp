#include "EnemyState.h"
#include "Enemy.h"

void BaseEnemyState::Initialize(Enemy* enemy) {
	enemy_ = enemy;
}


void  EnemyStateApproach::Initialize(Enemy* enemy) {
	BaseEnemyState::Initialize(enemy);
	enemy_->Shot();
}

void EnemyStateApproach::Update() {
	enemy_->SetLocalTranslate(enemy_->GetLocalTranslate() + approachVelocity_ * NemoEngine::GetDeltaTime());

	if (enemy_->GetLocalTranslate().z < kLeaveLineZ_) {
		enemy_->ChangeStateRequest(std::move(std::make_unique<EnemyStateLeave>()));
	}
}

void  EnemyStateLeave::Initialize(Enemy* enemy) {
	BaseEnemyState::Initialize(enemy);
	enemy_->ShotCallClear();
}


void EnemyStateLeave::Update() {
	enemy_->SetLocalTranslate(enemy_->GetLocalTranslate() + leaveVelocity_ * NemoEngine::GetDeltaTime());
}