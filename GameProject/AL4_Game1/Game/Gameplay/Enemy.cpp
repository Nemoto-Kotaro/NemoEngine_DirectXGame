#include "Enemy.h"
#define NOMINMAX
#include "Game/Scene/GameScene.h"
#include "Player.h"

#include <NemoEngine/Core/Utility/Easing/Easing.h>
#include <cmath>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>

using namespace NemoEngine;


void Enemy::RegisterGlobalVariables() {
	GlobalVariables* globalVariables = GetGlobalVariables();
	const char* groupName = "Enemy";
	GetGlobalVariables()->CreateGroup(groupName);
	globalVariables->AddItem(groupName, "kWidth", kWidth);
	globalVariables->AddItem(groupName, "kHeight", kHeight);
	globalVariables->AddItem(groupName, "kWalkSpeed", kWalkSpeed);
}

void Enemy::ApplyGlobalVariables() {
	GlobalVariables* globalVariables = GetGlobalVariables();
	const char* groupName = "Enemy";
	kWidth = globalVariables->GetValue<float>(groupName, "kWidth");
	kHeight = globalVariables->GetValue<float>(groupName, "kHeight");
	kWalkSpeed = globalVariables->GetValue<float>(groupName, "kWalkSpeed");
}

///=============初期化処理=============
void Enemy::Initialize(Model* model, GameScene* gameScene, const Vector3& position) {
	assert(model);
	model_ = model;
	worldTransform_ = {};
	worldTransform_.translate = position;
	rotation_.y = std::numbers::pi_v<float> * -1.5f;
	worldTransform_.rotation = QuaternionMath::FromEuler(rotation_);

	

	gameScene_ = gameScene;

	walkTimer_ = 0.0f;
}

void Enemy::Update() {
	if (behaviorRequest_ != Behavior::kUnknown) {
		behavior_ = behaviorRequest_;
		switch (behavior_) {
		case Enemy::Behavior::kRoot:
			BehaviorRootInitialize();
			break;
		case Enemy::Behavior::kDeath:
			BehaviorDeathInitialize();
			break;
		default:
			break;
		}

		behaviorRequest_ = Behavior::kUnknown;
	}

	switch (behavior_) {
	case Enemy::Behavior::kRoot:
		BehaviorRootUpdate();
		break;
	case Enemy::Behavior::kDeath:
		BehaviorDeathUpdate();
		break;
	default:
		break;
	}
}

//===========各ビヘイビア===========

void Enemy::BehaviorRootInitialize() { isCollisionDisabled_ = false; }

void Enemy::BehaviorRootUpdate() {
	velocity_ = Vector3(-kWalkSpeed, 0.0f, 0.0f);

	worldTransform_.translate = velocity_ + worldTransform_.translate;

	// 歩きアニメーション
	walkTimer_ += 1.0f / 60.0f;

	float param = std::sin(walkTimer_);
	float degree = kWalkMotionAngleStart + kWalkMotionAngleEnd * (param + 1.0f) / 2.0f;
	rotation_.x = AngleMath::DegreeToRadian(degree);
}

void Enemy::BehaviorDeathInitialize() {
	deathCounter_ = 0.0f;
	isCollisionDisabled_ = true;
}

void Enemy::BehaviorDeathUpdate() {
	deathCounter_ += 1.0f / 60.0f;
	float t = deathCounter_ / deathDuration_;
	rotation_.x = std::lerp(0.0f, std::numbers::pi_v<float> * 0.5f, Ease::InSine(t));
	rotation_.y = std::lerp(std::numbers::pi_v<float> * -1.5f, std::numbers::pi_v<float> * -5.5f, Ease::InSine(t));

	if (deathCounter_ >= deathDuration_) {
		isDead_ = true;
	}
}

///=============更新処理の関数=============

void Enemy::OnCollision(Player* player) {
	if (behavior_ == Behavior::kDeath) {
		return;
	}

	if (player->IsAttack()) {
		behaviorRequest_ = Behavior::kDeath;

		Vector3 effectPos = ((worldTransform_.translate + player->GetWorldPosition()) / 2.0f);
		gameScene_->CreateHitEffect(effectPos);
	}
}
