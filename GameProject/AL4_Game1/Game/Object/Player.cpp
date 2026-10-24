#define NOMINMAX
#include "Player.h"
#include "../Camera/CameraArea.h"

#include "../System/BulletManager.h"

#ifdef USE_IMGUI

#include <imgui.h>

#endif // USE_IMGUI


#include <algorithm>


#include <cmath>
#include <numbers>

using namespace NemoEngine;

///=============================
/// 調整値の読み出しと適応
///=============================

void Player::RegisterGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->CreateGroup("Player");
	variables->AddItem("Player", "width", width_);
	variables->AddItem("Player", "height", height_);
	variables->AddItem("Player", "runSpeedLimit", runSpeedLimit_);
	variables->AddItem("Player", "gravityAcceleration", gravityAcceleration_);
	variables->AddItem("Player", "fallSpeedLimit", fallSpeedLimit_);
	variables->AddItem("Player", "jumpAcceleration", jumpAcceleration_);
	variables->AddItem("Player", "bulletSpeed", bulletSpeed_);
	variables->AddItem("Player", "rotationSpeed", rotationSpeed_);
	variables->AddItem("Player", "chargeTime", chargeTime_);
	variables->AddItem("Player", "shotCooldownTime", shotCooldownTime_);
	variables->AddItem("Player", "bulletDamage", bulletDamage_);
	variables->AddItem("Player", "chargedBulletDamage", chargedBulletDamage_);
	variables->AddItem("Player", "bulletScale", bulletScale_);
	variables->AddItem("Player", "chargedBulletScale", chargedBulletScale_);
	PlayerBullet::RegisterGlobalVariables();
}

void Player::ApplyGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->ApplyValue("Player", "width", width_);
	variables->ApplyValue("Player", "height", height_);
	variables->ApplyValue("Player", "runSpeedLimit", runSpeedLimit_);
	variables->ApplyValue("Player", "gravityAcceleration", gravityAcceleration_);
	variables->ApplyValue("Player", "fallSpeedLimit", fallSpeedLimit_);
	variables->ApplyValue("Player", "jumpAcceleration", jumpAcceleration_);
	variables->ApplyValue("Player", "bulletSpeed", bulletSpeed_);
	variables->ApplyValue("Player", "rotationSpeed", rotationSpeed_);
	variables->ApplyValue("Player", "chargeTime", chargeTime_);
	variables->ApplyValue("Player", "shotCooldownTime", shotCooldownTime_);
	variables->ApplyValue("Player", "bulletDamage", bulletDamage_);
	variables->ApplyValue("Player", "chargedBulletDamage", chargedBulletDamage_);
	variables->ApplyValue("Player", "bulletScale", bulletScale_);
	variables->ApplyValue("Player", "chargedBulletScale", chargedBulletScale_);
	runSpeedLimit_ = (std::max)(runSpeedLimit_, 0.0f);
	chargeTime_ = (std::max)(chargeTime_, 0.0f);
	shotCooldownTime_ = (std::max)(shotCooldownTime_, 0.0f);
	bulletDamage_ = (std::max)(bulletDamage_, int32_t{0});
	chargedBulletDamage_ = (std::max)(chargedBulletDamage_, int32_t{0});
	bulletScale_ = (std::max)(bulletScale_, 0.01f);
	chargedBulletScale_ = (std::max)(chargedBulletScale_, 0.01f);
	PlayerBullet::ApplyGlobalVariables();
}



///=============================
///基本処理
///=============================

void Player::Initialize(BulletManager* bulletManager, const Vector3& position, float groundY) {
	groundY_ = groundY;
	GetTransform() = {};
	GetTransform().translate = position;
	velocity_ = {};
	isOnGround_ = false;
	SetModel(CreatePrimitiveModel(PrimitiveType::Cube));
	GetModel().GetMaterial(0).color = { 0.3f, 0.7f, 1.0f, 1.0f };
	bulletManager_ = bulletManager;
	chargeTimer_ = 0.0f;
	shotCooldownTimer_ = 0.0f;
	isCharging_ = false;
	isShotPressed_ = false;
}

void Player::OnUpdate() {
	ApplyGlobalVariables();
	frameMove_ = {};
	MoveInput();
	CorrectMovement();

	Rotation();
	Shot();

	DebugImGui();
}

void Player::OnDraw() {
	GetTransform().scale = { width_ / 2, height_ / 2, width_ / 2 };
	DrawModel(GetModel(), GetTransform());
}

void Player::ScrollPush(const CameraArea& area) {
	Vector3& position = GetTransform().translate;
	const Vector3 previous = position;
	position = area.ClampInside(position, GetHalfSize());
	if (std::abs(position.x - previous.x) > 0.0001f) { velocity_.x = 0.0f; }
	if (std::abs(position.y - previous.y) > 0.0001f) {
		velocity_.y = 0.0f;
		isOnGround_ = position.y > previous.y;
	}
}

void Player::ScrollPushLeft(float left) {
	Vector3& position = GetTransform().translate;
	const float minimumX = left + GetHalfSize().x;
	if (position.x < minimumX) {
		position.x = minimumX;
		velocity_.x = 0.0f;
	}
}


///=============================
/// 更新処理の中の関数
///=============================

void Player::MoveInput() {
	const float deltaTime = GetDeltaTime();
	velocity_.x = 0.0f;
	if (IsKeyPress(DIK_RIGHT)) velocity_.x += runSpeedLimit_;
	if (IsKeyPress(DIK_LEFT)) velocity_.x -= runSpeedLimit_;

	if (isOnGround_) {
		if (IsKeyTrigger(DIK_UP)) velocity_.y = jumpAcceleration_;
	} else {
		velocity_.y = std::max(velocity_.y - gravityAcceleration_ * deltaTime, -fallSpeedLimit_);
	}

	frameMove_ += velocity_ * deltaTime;

	if (velocity_.x > 0.0f) {
		dir_ = Dir::kRight;
	} else if (velocity_.x < 0.0f) {
		dir_ = Dir::kLeft;
	}
}

void Player::Rotation() {
	const Vector3 direction = GetFacingDirection();
	Quaternion targetRotation = QuaternionMath::LookRotation(direction, Vector3(0.0f, 1.0f, 0.0f));
	const float rotateSpeed = rotationSpeed_ * std::numbers::pi_v<float>;
	GetTransform().rotation = QuaternionMath::RotateTowards(GetTransform().rotation, targetRotation, rotateSpeed * NemoEngine::GetDeltaTime());
}

void Player::Shot() {
	UpdateShot(IsKeyPress(DIK_SPACE) || IsPadPress(PadButton::A), GetDeltaTime());
}

void Player::UpdateShot(bool isPressed, float deltaTime) {
	deltaTime = (std::max)(deltaTime, 0.0f);
	shotCooldownTimer_ = (std::max)(shotCooldownTimer_ - deltaTime, 0.0f);
	const bool wasPressed = isShotPressed_;
	isShotPressed_ = isPressed;

	if (isPressed) {
		if (!wasPressed && shotCooldownTimer_ <= 0.0f) {
			isCharging_ = true;
			chargeTimer_ = 0.0f;
		}
		if (isCharging_) chargeTimer_ = (std::min)(chargeTimer_ + deltaTime, chargeTime_);
		return;
	}

	if (!isCharging_) return;
	FireBullet(chargeTimer_ >= chargeTime_);
	isCharging_ = false;
	chargeTimer_ = 0.0f;
}

void Player::FireBullet(bool isCharged) {
	auto bullet = std::make_unique<PlayerBullet>();
	const Vector3 velocity = GetFacingDirection() * bulletSpeed_;
	const int32_t damage = isCharged ? chargedBulletDamage_ : bulletDamage_;
	const float scale = isCharged ? chargedBulletScale_ : bulletScale_;
	bullet->Initialize(GetTransform().translate, velocity, damage, scale);
	bulletManager_->AddPlayerBullet(std::move(bullet));
	shotCooldownTimer_ = shotCooldownTime_;
}


void Player::CorrectMovement() {
    GetTransform().translate += frameMove_;
    const float standingY = groundY_ + height_ * 0.5f;
    if (GetTransform().translate.y <= standingY && velocity_.y <= 0.0f) {
        GetTransform().translate.y = standingY;
        velocity_.y = 0.0f;
        isOnGround_ = true;
    } else {
        isOnGround_ = false;
    }
}


void Player::DebugImGui() {
#ifdef USE_IMGUI
	ImGui::Begin("PlyaerDebug");

	ImGui::Text("Player.pos %.2f,%.2f,%.2f", GetTransform().translate.x, GetTransform().translate.y, GetTransform().translate.z);
	ImGui::Text("Charge: %.2f / %.2f", chargeTimer_, chargeTime_);
	ImGui::Text("Shot Cooldown: %.2f", shotCooldownTimer_);

	ImGui::End();
#endif // USE_IMGUI

}


///=========================
/// ヘルパー
///=========================

NemoEngine::Vector3 Player::GetFacingDirection() const {
	return dir_ == Dir::kRight ? NemoEngine::Vector3{ 1.0f, 0.0f, 0.0f } : NemoEngine::Vector3{ -1.0f, 0.0f, 0.0f };
}
