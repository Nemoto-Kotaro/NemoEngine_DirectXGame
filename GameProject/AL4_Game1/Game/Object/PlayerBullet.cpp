#include "PlayerBullet.h"
#include "Game/Config/CollisionConfig.h"

using namespace NemoEngine;

void PlayerBullet::Initialize(const Vector3& spawnPoint, const Vector3& velocity) {
	auto& collider = AddCollider(std::make_unique<SphereShape>(radius_));
	collider.SetLayer(CollisionLayer_PlayerBullet);
	collider.SetMask(~(CollisionLayer_Player | CollisionLayer_PlayerBullet));

	SetModel(NemoEngine::ModelLoad("resources/Models/Bullet/Bullet.obj"));
	deathTimer_ = lifeTime_;
	GetTransform().translate = spawnPoint;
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
