#include "PlayerBullet.h"
#include "Game/Config/CollisionConfig.h"
#include <algorithm>

using namespace NemoEngine;

void PlayerBullet::RegisterGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->CreateGroup("PlayerBullet");
	variables->AddItem("PlayerBullet", "lifeTime", lifeTime_);
	variables->AddItem("PlayerBullet", "colliderRadius", colliderRadius_);
}

void PlayerBullet::ApplyGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->ApplyValue("PlayerBullet", "lifeTime", lifeTime_);
	variables->ApplyValue("PlayerBullet", "colliderRadius", colliderRadius_);
	lifeTime_ = (std::max)(lifeTime_, 0.0f);
	colliderRadius_ = (std::max)(colliderRadius_, 0.0f);
}

void PlayerBullet::Initialize(const Vector3& spawnPoint, const Vector3& velocity) {
	Initialize(spawnPoint, velocity, 1, 1.0f);
}

void PlayerBullet::Initialize(const Vector3& spawnPoint, const Vector3& velocity, int32_t damage, float scale) {
	damage_ = (std::max)(damage, int32_t{0});
	scale = (std::max)(scale, 0.01f);
	auto& collider = AddCollider(std::make_unique<SphereShape>(colliderRadius_ * scale));
	collider.SetLayer(CollisionLayer_PlayerBullet);
	collider.SetMask(~(CollisionLayer_Player | CollisionLayer_PlayerBullet));

	SetModel(NemoEngine::ModelLoad("resources/Models/Bullet/Bullet.obj"));
	deathTimer_ = lifeTime_;
	isDead_ = false;
	GetTransform().translate = spawnPoint;
	GetTransform().scale = { scale, scale, scale };
	GetTransform().rotation = QuaternionMath::LookRotation(Vector3Math::Normalize(velocity), { 0,1,0 });
	velocity_ = velocity;
}



void PlayerBullet::OnUpdate() {
	deathTimer_ -= NemoEngine::GetDeltaTime();
	if (deathTimer_ <= 0.0f) {
		isDead_ = true;
	}

	GetTransform().translate += velocity_ * NemoEngine::GetDeltaTime();
}

void PlayerBullet::OnDraw() {
	DrawModel(GetModel(),GetTransform());
}
