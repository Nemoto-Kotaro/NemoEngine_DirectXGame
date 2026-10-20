#include "ShieldEnemy.h"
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


void ShieldEnemy::RegisterGlobalVariables() {
	GlobalVariables* globalVariables = GetGlobalVariables();
	const char* groupName = "ShieldEnemy";
	GetGlobalVariables()->CreateGroup(groupName);
	globalVariables->AddItem(groupName, "kWidth", kWidth);
	globalVariables->AddItem(groupName, "kHeight", kHeight);
	globalVariables->AddItem(groupName, "kWalkSpeed", kWalkSpeed);
}

void ShieldEnemy::ApplyGlobalVariables() {
	GlobalVariables* globalVariables = GetGlobalVariables();
	const char* groupName = "ShieldEnemy";
	kWidth = globalVariables->GetValue<float>(groupName, "kWidth");
	kHeight = globalVariables->GetValue<float>(groupName, "kHeight");
	kWalkSpeed = globalVariables->GetValue<float>(groupName, "kWalkSpeed");
}

///=============初期化処理=============
void ShieldEnemy::Initialize(Model* model, GameScene* gameScene, const Vector3& position) {
	assert(model);
	model_ = model;
	worldTransform_ = {};
	worldTransform_.translate = position;
	rotation_.y = AngleMath::DegreeToRadian(kWalkMotionAngleStart);
	worldTransform_.rotation = QuaternionMath::FromEuler(rotation_);
	

	gameScene_ = gameScene;

	walkTimer_ = 0.0f;
}

void ShieldEnemy::Update() {
	if (behaviorRequest_ != Behavior::kUnknown) {
		behavior_ = behaviorRequest_;
		switch (behavior_) {
		case Behavior::kRoot:
			BehaviorRootInitialize();
			break;
		case Behavior::kDeath:
			BehaviorDeathInitialize();
			break;
		case Behavior::kGuard:
			BehaviorGuardInitialize();
			break;
		default:
			break;
		}

		behaviorRequest_ = Behavior::kUnknown;
	}

	switch (behavior_) {
	case Behavior::kRoot:
		BehaviorRootUpdate();
		break;
	case Behavior::kDeath:
		BehaviorDeathUpdate();
		break;
	case Behavior::kGuard:
		BehaviorGuardUpdate();
		break;
	default:
		break;
	}
}

//===========各ビヘイビア===========

void ShieldEnemy::BehaviorRootInitialize() { isCollisionDisabled_ = false; }

void ShieldEnemy::BehaviorRootUpdate() {
	velocity_ = Vector3(-kWalkSpeed, 0.0f, 0.0f);

	worldTransform_.translate = velocity_ + worldTransform_.translate;

	// 歩きアニメーション
	walkTimer_ += 1.0f / 60.0f;

	float param = std::cos(walkTimer_);
	float degree = kWalkMotionAngleStart + kWalkMotionAngleEnd * (param + 1.0f) / 2.0f;
	rotation_.y = AngleMath::DegreeToRadian(degree);
}

void ShieldEnemy::BehaviorDeathInitialize() {
	deathCounter_ = 0.0f;
	isCollisionDisabled_ = true;
}

void ShieldEnemy::BehaviorDeathUpdate() {
	deathCounter_ += 1.0f / 60.0f;
	float t = deathCounter_ / deathDuration_;
	rotation_.x = std::lerp(0.0f, std::numbers::pi_v<float> * 0.5f, Ease::InSine(t));
	rotation_.y = std::lerp(std::numbers::pi_v<float> * -1.5f, std::numbers::pi_v<float> * -5.5f, Ease::InSine(t));

	if (deathCounter_ >= deathDuration_) {
		isDead_ = true;
	}
}

void ShieldEnemy::BehaviorGuardInitialize() { guardCounter_ = 0.0f; }

void ShieldEnemy::BehaviorGuardUpdate() {
	guardCounter_ += 1.0f / 60.0f;
	float t = guardCounter_ / guardDuration_;
	float param = std::sin(t * std::numbers::pi_v<float>);
	rotation_.x = param * AngleMath::DegreeToRadian(60.0f);
	if (guardCounter_ >= guardDuration_) {
		behaviorRequest_ = Behavior::kRoot;
	}
}

///=============更新処理の関数=============

void ShieldEnemy::OnCollision(Player* player) {
	if (behavior_ == Behavior::kDeath) {
		return;
	}

	if (player->IsAttack()) {
		// 左右向かい合う(向いている向きが違う)ならガード
		if (player->GetLRDirection() != lrDirection_) {
			player->RequestKnockback();
			Vector3 effectPos = ((worldTransform_.translate + player->GetWorldPosition()) / 2.0f);
			gameScene_->CreateGuardEffect(effectPos);
			behaviorRequest_ = Behavior::kGuard;
			return;
		}

		behaviorRequest_ = Behavior::kDeath;

		Vector3 effectPos = ((worldTransform_.translate + player->GetWorldPosition()) / 2.0f);
		gameScene_->CreateHitEffect(effectPos);
	}
}
