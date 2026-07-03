#include "Player.h"
#include <algorithm>
#include "../../System/BulletManager.h"
#include "../../System/LockOn.h"
#include "../Enemy/Enemy.h"
#include "../Bullet/PlayerBullet.h"

//====================================================
//初期化:更新:描画
//====================================================

void Player::Initialize(BulletManager* bulletManger, Transform* parent, Camera* camera) {
	collider_.SetOwner(this);
	collider_.SetRadius(kColliderRadius);
	collider_.SetLayer(CollisionLayer_Player);
	collider_.SetMask(~(CollisionLayer_Player | CollisionLayer_PlayerBullet));

	localTransform_.translate.z = 8.0f;

	bulletManger_ = bulletManger;
	model_ = NemoEngine::ModelLoad("resources/Models/ALPlayer/AL3Player.obj");
	reticleModel_ = NemoEngine::ModelLoad("resources/Models/Reticle/Reticle.obj");
	parent_.Initialize(parent);

	camera_ = camera;
}


void Player::Update() {

	ImGui::Begin("Player");
	ImGui::DragFloat3("taraslete", &localTransform_.translate.x, 0.1f);
	ImGui::End();

	Rotate();
	Move();
	Attack();




	localTransform_.translate.x = std::clamp(localTransform_.translate.x, -kMoveLimitX + GetHalfSize().x, kMoveLimitX - GetHalfSize().x);
	localTransform_.translate.y = std::clamp(localTransform_.translate.y, -kMoveLimitY + GetHalfSize().y, kMoveLimitY - GetHalfSize().y);
}

void Player::PostUpdate() {
	worldTransform_ = parent_.EvaluateParentTransform() * localTransform_;
	for (uint32_t i = 0; i < kReticleCount; i++) {
		Vector3 offset = { 0.0f,0.0f,kDistancePlayerTo3DReticle * static_cast<float>(i + 1) };
		//実質的にはプレイヤーを親に持つ&offsetだけ位置がずれてるだけ
		Transform local{};
		local.translate = offset;

		reticleTransform_[i] = worldTransform_ * local;
	}

	Vector3 positionReticle = TransformCoord(TransformCoord(reticleTransform_[0].translate, camera_->GetViewProjection3DMatrix()), camera_->Get2DViewportMatrix());
	reticle2dPosition_ = { positionReticle.x,positionReticle.y };
}


void Player::Draw() {
	NemoEngine::DrawModel(model_, worldTransform_);
	for (uint32_t i = 0; i < kReticleCount; i++) {
		NemoEngine::DrawModel(reticleModel_, reticleTransform_[i]);
	}
}

void Player::OnCollision() {
	isDead_ = true;
}

//====================================================
//調整値の登録と適応関数
//====================================================


void Player::RegisterGlobalVariables() {
	NemoEngine::GetGlobalVariables()->CreatGroup(className);

	NemoEngine::GetGlobalVariables()->AddItem(className, "kCharacterSpeed", kCharacterSpeed);
}

void Player::ApplyGlobalVariables() {
	kCharacterSpeed = NemoEngine::GetGlobalVariables()->GetValue<float>(className, "kCharacterSpeed");
}



//====================================================
//更新の内部関数
//====================================================

void Player::Move() {
	if (!NemoEngine::IsPadConnected()) {
		return;
	}

	Vector3 move = { 0.0f,0.0f,0.0f };

	move.x += NemoEngine::GetLeftStick().x * kCharacterSpeed;
	move.y += NemoEngine::GetLeftStick().y * kCharacterSpeed;

	localTransform_.translate += move * NemoEngine::GetDeltaTime();
}

void Player::Rotate() {
	if (NemoEngine::IsKeyPress(DIK_LEFT)) {
		Quaternion rotate = QuaternionMath::RotateY(-kRotSpeed * NemoEngine::GetDeltaTime());
		localTransform_.rotation = QuaternionMath::Multiply(localTransform_.rotation, rotate);
	} else if (NemoEngine::IsKeyPress(DIK_RIGHT)) {
		Quaternion rotate = QuaternionMath::RotateY(kRotSpeed * NemoEngine::GetDeltaTime());
		localTransform_.rotation = QuaternionMath::Multiply(localTransform_.rotation, rotate);
	}
}

void Player::Attack() {
	if (!NemoEngine::IsPadConnected()) {
		return;
	}

	if (NemoEngine::IsPadTrigger(XINPUT_GAMEPAD_RIGHT_SHOULDER)) {
		std::unique_ptr<PlayerBullet> bullet = std::make_unique<PlayerBullet>();
		Quaternion direction;
		if (lockOn_->GetTarget_()) {
			Enemy* target = lockOn_->GetTarget_();
			direction = QuaternionMath::LookRotation(Vector3Math::Normalize(target->GetTransform().translate - worldTransform_.translate), Vector3(0.0f, 1.0f, 0.0f));
		}else{
			direction = QuaternionMath::LookRotation(Vector3Math::Normalize(reticleTransform_[0].translate - worldTransform_.translate), Vector3(0.0f, 1.0f, 0.0f));
		}

		bullet->Initialize(worldTransform_.translate, direction,kBulletSpeed);
		bulletManger_->AddPlayerBullet(std::move(bullet));
	}
}
