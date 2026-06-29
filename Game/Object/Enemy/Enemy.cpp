#include "Enemy.h"
#include "../../System/BulletManager.h"
#include "../Bullet/EnemyBullet.h"


void(Enemy::* Enemy::spFuncTable[])() = {
	&Enemy::ApproachUpdate,
	&Enemy::LeaveUpdate,
};

void Enemy::Initialize(BulletManager* bulletManger, Transform* parent) {
	collider_.SetOwner(this);
	collider_.SetRadius(kColliderRadius);
	collider_.SetLayer(CollisionLayer_Enemy);
	collider_.SetMask(~(CollisionLayer_Enemy | CollisionLayer_EnemyBullet));

	bulletManger_ = bulletManger;
	model_ = NemoEngine::ModelLoad("resources/Models/Enemy/ALEnemy.obj");
	localTransform_ = { .translate{ 0.0f,0.0f,30.0f } };
	parent_.Initialize(parent);
}


void Enemy::Update() {
	(this->*spFuncTable[static_cast<size_t>(phase_)])();

}

void Enemy::PostUpdate() {
	worldTransform_ = parent_.EvaluateParentTransform() * localTransform_;
}


void Enemy::Draw() {
	NemoEngine::DrawModel(model_, worldTransform_);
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
		Vector3 velocity = Vector3Math::Normalize(playerData_.transform.translate - worldTransform_.translate) * kBulletSpeed;
		bullet->Initialize(worldTransform_.translate, velocity);
		bulletManger_->AddEnemyBullet(std::move(bullet));
	}
}

void Enemy::ApproachUpdate() {
	localTransform_.translate += approachVelocity_ * NemoEngine::GetDeltaTime();

	Shot();

	if (localTransform_.translate.z < kLeaveLineZ_) {
		phase_ = Phase::Leave;
	}
}

void Enemy::LeaveUpdate() {
	localTransform_.translate += leaveVelocity_ * NemoEngine::GetDeltaTime();

}