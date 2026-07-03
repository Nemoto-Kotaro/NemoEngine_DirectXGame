#include "Enemy.h"
#include "../../System/BulletManager.h"
#include "../Bullet/EnemyBullet.h"



void Enemy::Initialize(BulletManager* bulletManger, Transform* parent) {
	collider_.SetOwner(this);
	collider_.SetRadius(kColliderRadius);
	collider_.SetLayer(CollisionLayer_Enemy);
	collider_.SetMask(~(CollisionLayer_Enemy | CollisionLayer_EnemyBullet));

	bulletManger_ = bulletManger;
	model_ = NemoEngine::ModelLoad("resources/Models/Enemy/ALEnemy.obj");
	parent_.Initialize(parent);
	worldTransform_ = parent_.EvaluateParentTransform() * localTransform_;

	ChangeStateRequest(std::move(std::make_unique<EnemyStateApproach>()));
}


void Enemy::Update() {
	if (nextState_) {
		ChangeState(std::move(nextState_));
		nextState_.reset();
	}

	state_->Update();


	timedCalls_.remove_if([](const std::unique_ptr<TimedCall>& timedCall) {
		if (timedCall->IsFinished()) {
			return true;
		}

		return false;
	});


	for (auto& timedCall : timedCalls_) {
		timedCall->Update();
	}

	for (std::unique_ptr<TimedCall>& call : shotPending_) {
		timedCalls_.push_back(std::move(call));
	}

	shotPending_.clear();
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


void Enemy::ChangeStateRequest(std::unique_ptr<BaseEnemyState> state) {
	nextState_ = std::move(state);
}

void Enemy::ChangeState(std::unique_ptr<BaseEnemyState> state) {
	state->Initialize(this);
	state_ = std::move(state);
}

void Enemy::Shot() {
	Fire();

	std::function<void(void)> callback = std::bind(&Enemy::Shot, this);
	std::unique_ptr<TimedCall> timedCall = std::make_unique<TimedCall>(callback, kFireInterval);
	shotPending_.push_back(std::move(timedCall));
}


void Enemy::Fire() {
	std::unique_ptr<EnemyBullet> bullet = std::make_unique<EnemyBullet>();
	Quaternion direction = QuaternionMath::LookRotation(Vector3Math::Normalize(playerData_.transform.translate - worldTransform_.translate), Vector3(0.0f, 1.0f, 0.0f));
	bullet->Initialize(worldTransform_.translate, direction, kBulletSpeed);
	bulletManger_->AddEnemyBullet(std::move(bullet));
}