#define NOMINMAX
#include "Player.h"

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
	variables->AddItem("Player", "acceleration", acceleration_);
	variables->AddItem("Player", "runSpeedLimit", runSpeedLimit_);
	variables->AddItem("Player", "bulletSpeed", bulletSpeed_);
	variables->AddItem("Player", "rotationSpeed", rotationSpeed_);
}

void Player::ApplyGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->ApplyValue("Player", "width", width_);
	variables->ApplyValue("Player", "height", height_);
	variables->ApplyValue("Player", "acceleration", acceleration_);
	variables->ApplyValue("Player", "runSpeedLimit", runSpeedLimit_);
	variables->ApplyValue("Player", "bulletSpeed", bulletSpeed_);
	variables->ApplyValue("Player", "rotationSpeed", rotationSpeed_);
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

void Player::ScrollPush(const Vector3& cameraPosition, float halfWidth, float halfHeight) {
	ScrollPushLeft(cameraPosition.x - halfWidth);
	Vector3& position = GetTransform().translate;
	const Vector3 halfSize = GetHalfSize();
	const Vector2 minimum{ cameraPosition.x - halfWidth, cameraPosition.y - halfHeight };
	const Vector2 maximum{ cameraPosition.x + halfWidth, cameraPosition.y + halfHeight };
	if (position.x > maximum.x - halfSize.x) {
		position.x = maximum.x - halfSize.x;
		velocity_.x = 0.0f;
	}
	if (position.y < minimum.y + halfSize.y) {
		position.y = minimum.y + halfSize.y;
		velocity_.y = 0.0f;
		isOnGround_ = true;
	} else if (position.y > maximum.y - halfSize.y) {
		position.y = maximum.y - halfSize.y;
		velocity_.y = 0.0f;
		isOnGround_ = false;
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
	const float attenuation = std::exp(-attenuation_ * deltaTime);


	if (isOnGround_) {
		if (IsKeyPress(DIK_RIGHT) || IsKeyPress(DIK_LEFT)) {
			const float direction = IsKeyPress(DIK_RIGHT) ? 1.0f : -1.0f;
			if (velocity_.x * direction < 0) { velocity_.x *= attenuation; }
			velocity_.x = std::clamp(velocity_.x + direction * acceleration_ * deltaTime, -runSpeedLimit_, runSpeedLimit_);
		} else {
			velocity_.x *= attenuation;
		}

		if (IsKeyPress(DIK_UP)) { velocity_.y += jumpAcceleration_; }
	} else {
		velocity_.y = std::max(velocity_.y - gravityAcceleration_ * deltaTime, -fallSpeedLimit_);
	}

	frameMove_ += velocity_ * deltaTime;

	if (IsKeyPress(DIK_RIGHT)) {
		dir_ = Dir::kRight;
	} else if (IsKeyPress(DIK_LEFT)) {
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
	if (IsKeyPress(DIK_SPACE) || IsPadPress(PadButton::A)) {
		std::unique_ptr<PlayerBullet> bullet = std::make_unique<PlayerBullet>();
		Vector3 velocity;


		velocity = GetFacingDirection() * bulletSpeed_;

		bullet->Initialize(GetTransform().translate, velocity);
		bulletManager_->AddPlayerBullet(std::move(bullet));

	}
}


void Player::CorrectMovement() {
    GetTransform().translate += frameMove_;
    const float standingY = groundY_ + height_ * 0.5f;
    if (GetTransform().translate.y <= standingY && velocity_.y <= 0.0f) {
        GetTransform().translate.y = standingY;
        if (!isOnGround_) velocity_.x *= 1.0f - landingAttenuation_;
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

	ImGui::End();
#endif // USE_IMGUI

}


///=========================
/// ヘルパー
///=========================

NemoEngine::Vector3 Player::GetFacingDirection() const {
	return dir_ == Dir::kRight ? NemoEngine::Vector3{ 1.0f, 0.0f, 0.0f } : NemoEngine::Vector3{ -1.0f, 0.0f, 0.0f };
}
