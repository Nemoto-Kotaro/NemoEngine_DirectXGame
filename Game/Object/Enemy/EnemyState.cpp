#include "EnemyState.h"
#include "Enemy.h"

void BaseEnemyState::SetEnemy(Enemy* enemy) {
	enemy_ = enemy;
}

void EnemyStateApproach::Update() {
	enemy_->SetLocalTranslate(enemy_->GetLocalTranslate() + approachVelocity_ * NemoEngine::GetDeltaTime());

	enemy_->Shot();

	if (enemy_->GetLocalTranslate().z < kLeaveLineZ_) {

		enemy_->ChangeState(std::move(std::make_unique<EnemyStateLeave>()));
	}
}

void EnemyStateLeave::Update() {
	enemy_->SetLocalTranslate(enemy_->GetLocalTranslate() + leaveVelocity_ * NemoEngine::GetDeltaTime());
}