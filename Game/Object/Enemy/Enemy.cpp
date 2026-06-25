#include "Enemy.h"
#include "../../System/BulletManager.h"
#include "../Bullet/EnemyBullet.h"

void Enemy::Initialize(BulletManager* bulletManger) {
	collider_.SetOwner(this);
	collider_.SetRadius(kColliderRadius);
	collider_.SetLayer(CollisionLayer_Enemy);
	collider_.SetMask(~(CollisionLayer_Enemy | CollisionLayer_EnemyBullet));

	bulletManger_ = bulletManger;
	model_ = NemoEngine::ModelLoad("resources/Models/Enemy/ALEnemy.obj");
	transform_ = { .translate{ 0.0f,0.0f,20.0f } };
}


void Enemy::Update() {
	switch (phase_) {
		case Enemy::Phase::Approach:
		default:
		ApproachUpdate();
		Shot();
		break;
		case Enemy::Phase::Leave:
		LeaveUpdate();
		break;
	}

}


void Enemy::Draw() {
	NemoEngine::DrawModel(model_, transform_);
}


void Enemy::OnCollision() {
	isDead_ = true;
}

//====================================================
//調整値の登録と適応関数
//====================================================


void Enemy::RegisterGlobalVariables() {
	NemoEngine::GetGlobalVariables()->CreatGroup(className);

}

void Enemy::ApplyGlobalVariables() {

}


//====================================================
//更新処理関数
//====================================================


void Enemy::Shot() {
	fireTimer_ += NemoEngine::GetDeltaTime();

	if (fireTimer_ >= kFireInterval) {
		fireTimer_ = 0;
		std::unique_ptr<EnemyBullet> bullet = std::make_unique<EnemyBullet>();
		Vector3 dir = Vector3Math::Normalize(playerData_.transform.translate - transform_.translate);
		bullet->Initialize(transform_.translate, dir * kBulletSpeed);
		bulletManger_->AddEnemyBullet(std::move(bullet));
	}
}

void Enemy::ApproachUpdate() {
	transform_.translate += approachVelocity_ * NemoEngine::GetDeltaTime();

	if (transform_.translate.z < kLeaveLineZ_) {
		phase_ = Phase::Leave;
	}
}

void Enemy::LeaveUpdate() {
	transform_.translate += leaveVelocity_ * NemoEngine::GetDeltaTime();

}