#define NOMINMAX
#include "Player.h"
#include "Game/System/GameSound.h"
#include "Game/Config/CollisionConfig.h"
#include <NemoEngine/Core/Utility/Easing/Easing.h>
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
	variables->AddItem("Player", "defeatBlinkTime", defeatBlinkTime_);
	variables->AddItem("Player", "defeatStopTime", defeatStopTime_);
	variables->AddItem("Player", "defeatBurstTime", defeatBurstTime_);
	variables->AddItem("Player", "modelRadius", modelRadius_);
	variables->AddItem("Player", "bodyScale", bodyScale_);
	variables->AddItem("Player", "bodyOffset", bodyOffset_);
	variables->AddItem("Player", "armScale", armScale_);
	variables->AddItem("Player", "armFollowResponse", armFollowResponse_);
	variables->AddItem("Player", "armMaxLag", armMaxLag_);
	variables->AddItem("Player", "armRecoilDistance", armRecoilDistance_);
	variables->AddItem("Player", "armRecoilTime", armRecoilTime_);
	variables->AddItem("Player", "armRecoilHoldTime", armRecoilHoldTime_);
	variables->AddItem("Player", "armRecoilReturnTime", armRecoilReturnTime_);
	variables->AddItem("Player", "leftArmOffset", armOffsets_[0]);
	variables->AddItem("Player", "leftArmRotation", armRotations_[0]);
	variables->AddItem("Player", "leftArmChargeOffset", armChargeOffsets_[0]);
	variables->AddItem("Player", "leftArmChargeRotation", armChargeRotations_[0]);
	variables->AddItem("Player", "leftArmMoveOffset", armMoveOffsets_[0]);
	variables->AddItem("Player", "leftArmMoveRotation", armMoveRotations_[0]);
	variables->AddItem("Player", "leftArmRecoilOffset", armRecoilOffsets_[0]);
	variables->AddItem("Player", "rightArmOffset", armOffsets_[1]);
	variables->AddItem("Player", "rightArmRotation", armRotations_[1]);
	variables->AddItem("Player", "rightArmChargeOffset", armChargeOffsets_[1]);
	variables->AddItem("Player", "rightArmChargeRotation", armChargeRotations_[1]);
	variables->AddItem("Player", "rightArmMoveOffset", armMoveOffsets_[1]);
	variables->AddItem("Player", "rightArmMoveRotation", armMoveRotations_[1]);
	variables->AddItem("Player", "rightArmRecoilOffset", armRecoilOffsets_[1]);
	variables->AddItem("Player", "width", width_);
	variables->AddItem("Player", "height", height_);
	variables->AddItem("Player", "contactDamage", contactDamage_);
	variables->AddItem("Player", "knockbackTime", knockbackTime_);
	variables->AddItem("Player", "damageShakeFrequency", damageShakeFrequency_);
	variables->AddItem("Player", "damageShakeAmplitude", damageShakeAmplitude_);
	variables->AddItem("Player", "damageShakeTime", damageShakeTime_);
	variables->AddItem("Player", "knockbackAngle", knockbackAngle_);
	variables->AddItem("Player", "invincibleTime", invincibleTime_);
	variables->AddItem("Player", "invincibleBlinkIntervalTime", invincibleBlinkIntervalTime_);
	variables->AddItem("Player", "runSpeedLimit", runSpeedLimit_);
	variables->AddItem("Player", "gravityAcceleration", gravityAcceleration_);
	variables->AddItem("Player", "fallSpeedLimit", fallSpeedLimit_);
	variables->AddItem("Player", "jumpSpeed", jumpSpeed_);
	variables->AddItem("Player", "doubleJumpSpeed", doubleJumpSpeed_);
	variables->AddItem("Player", "bulletSpeed", bulletSpeed_);
	variables->AddItem("Player", "rotationSpeed", rotationSpeed_);
	variables->AddItem("Player", "chargeTime", chargeTime_);
	variables->AddItem("Player", "chargeJumpMultiplier", chargeJumpMultiplier_);
	variables->AddItem("Player", "chargeMoveMultiplier", chargeMoveMultiplier_);
	variables->AddItem("Player", "shotCooldownTime", shotCooldownTime_);
	variables->AddItem("Player", "bulletDamage", bulletDamage_);
	variables->AddItem("Player", "chargedBulletDamage", chargedBulletDamage_);
	variables->AddItem("Player", "bulletScale", bulletScale_);
	variables->AddItem("Player", "chargedBulletScale", chargedBulletScale_);
	variables->AddItem("Player", "chargeParticleRadius", chargeParticleRadius_);
	variables->AddItem("Player", "chargeParticleLifeTime", chargeParticleLifeTime_);
	variables->AddItem("Player", "chargeParticleIntervalTime", chargeParticleIntervalTime_);
	variables->AddItem("Player", "chargeParticleSize", chargeParticleSize_);
	variables->AddItem("Player", "chargeCircleSize", chargeCircleSize_);
	variables->AddItem("Player", "chargeCirclePulseTime", chargeCirclePulseTime_);
	variables->AddItem("Player", "chargeEffectOffset", chargeEffectOffset_);
	variables->AddItem("Player", "chargeBallSize", chargeBallSize_);
	variables->AddItem("Player", "chargeBallGrowthTime", chargeBallGrowthTime_);
	variables->AddItem("Player", "chargeParticleOrbitSpeed", chargeParticleOrbitSpeed_);
	variables->AddItem("Player", "chargeCircleAlpha", chargeCircleAlpha_);
	variables->AddItem("Player", "chargeEffectFadeTime", chargeEffectFadeTime_);
	variables->AddItem("Player", "jumpRingTime", jumpRingTime_);
	variables->AddItem("Player", "jumpRingSize", jumpRingSize_);
	variables->AddItem("Player", "jumpRingAspect", jumpRingAspect_);
	variables->AddItem("Player", "jumpBillboardTilt", jumpBillboardTilt_);
	variables->AddItem("Player", "jumpSmokeLifeTime", jumpSmokeLifeTime_);
	variables->AddItem("Player", "jumpSmokeSize", jumpSmokeSize_);
	variables->AddItem("Player", "jumpSmokeSpeed", jumpSmokeSpeed_);
	variables->AddItem("Player", "jumpSmokeAlpha", jumpSmokeAlpha_);
	variables->AddItem("Player", "jumpSmokeCount", jumpSmokeCount_);
	PlayerBullet::RegisterGlobalVariables();
}

void Player::ApplyGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->ApplyValue("Player", "defeatBlinkTime", defeatBlinkTime_);
	variables->ApplyValue("Player", "defeatStopTime", defeatStopTime_);
	variables->ApplyValue("Player", "defeatBurstTime", defeatBurstTime_);
	variables->ApplyValue("Player", "modelRadius", modelRadius_);
	variables->ApplyValue("Player", "bodyScale", bodyScale_);
	variables->ApplyValue("Player", "bodyOffset", bodyOffset_);
	variables->ApplyValue("Player", "armScale", armScale_);
	variables->ApplyValue("Player", "armFollowResponse", armFollowResponse_);
	variables->ApplyValue("Player", "armMaxLag", armMaxLag_);
	variables->ApplyValue("Player", "armRecoilDistance", armRecoilDistance_);
	variables->ApplyValue("Player", "armRecoilTime", armRecoilTime_);
	variables->ApplyValue("Player", "armRecoilHoldTime", armRecoilHoldTime_);
	variables->ApplyValue("Player", "armRecoilReturnTime", armRecoilReturnTime_);
	variables->ApplyValue("Player", "leftArmOffset", armOffsets_[0]);
	variables->ApplyValue("Player", "leftArmRotation", armRotations_[0]);
	variables->ApplyValue("Player", "leftArmChargeOffset", armChargeOffsets_[0]);
	variables->ApplyValue("Player", "leftArmChargeRotation", armChargeRotations_[0]);
	variables->ApplyValue("Player", "leftArmMoveOffset", armMoveOffsets_[0]);
	variables->ApplyValue("Player", "leftArmMoveRotation", armMoveRotations_[0]);
	variables->ApplyValue("Player", "leftArmRecoilOffset", armRecoilOffsets_[0]);
	variables->ApplyValue("Player", "rightArmOffset", armOffsets_[1]);
	variables->ApplyValue("Player", "rightArmRotation", armRotations_[1]);
	variables->ApplyValue("Player", "rightArmChargeOffset", armChargeOffsets_[1]);
	variables->ApplyValue("Player", "rightArmChargeRotation", armChargeRotations_[1]);
	variables->ApplyValue("Player", "rightArmMoveOffset", armMoveOffsets_[1]);
	variables->ApplyValue("Player", "rightArmMoveRotation", armMoveRotations_[1]);
	variables->ApplyValue("Player", "rightArmRecoilOffset", armRecoilOffsets_[1]);
	variables->ApplyValue("Player", "width", width_);
	variables->ApplyValue("Player", "height", height_);
	variables->ApplyValue("Player", "contactDamage", contactDamage_);
	variables->ApplyValue("Player", "knockbackTime", knockbackTime_);
	variables->ApplyValue("Player", "damageShakeFrequency", damageShakeFrequency_);
	variables->ApplyValue("Player", "damageShakeAmplitude", damageShakeAmplitude_);
	variables->ApplyValue("Player", "damageShakeTime", damageShakeTime_);
	variables->ApplyValue("Player", "knockbackAngle", knockbackAngle_);
	variables->ApplyValue("Player", "invincibleTime", invincibleTime_);
	variables->ApplyValue("Player", "invincibleBlinkIntervalTime", invincibleBlinkIntervalTime_);
	variables->ApplyValue("Player", "runSpeedLimit", runSpeedLimit_);
	variables->ApplyValue("Player", "gravityAcceleration", gravityAcceleration_);
	variables->ApplyValue("Player", "fallSpeedLimit", fallSpeedLimit_);
	variables->ApplyValue("Player", "jumpSpeed", jumpSpeed_);
	variables->ApplyValue("Player", "doubleJumpSpeed", doubleJumpSpeed_);
	variables->ApplyValue("Player", "bulletSpeed", bulletSpeed_);
	variables->ApplyValue("Player", "rotationSpeed", rotationSpeed_);
	variables->ApplyValue("Player", "chargeTime", chargeTime_);
	variables->ApplyValue("Player", "chargeJumpMultiplier", chargeJumpMultiplier_);
	variables->ApplyValue("Player", "chargeMoveMultiplier", chargeMoveMultiplier_);
	variables->ApplyValue("Player", "shotCooldownTime", shotCooldownTime_);
	variables->ApplyValue("Player", "bulletDamage", bulletDamage_);
	variables->ApplyValue("Player", "chargedBulletDamage", chargedBulletDamage_);
	variables->ApplyValue("Player", "bulletScale", bulletScale_);
	variables->ApplyValue("Player", "chargedBulletScale", chargedBulletScale_);
	variables->ApplyValue("Player", "chargeParticleRadius", chargeParticleRadius_);
	variables->ApplyValue("Player", "chargeParticleLifeTime", chargeParticleLifeTime_);
	variables->ApplyValue("Player", "chargeParticleIntervalTime", chargeParticleIntervalTime_);
	variables->ApplyValue("Player", "chargeParticleSize", chargeParticleSize_);
	variables->ApplyValue("Player", "chargeCircleSize", chargeCircleSize_);
	variables->ApplyValue("Player", "chargeCirclePulseTime", chargeCirclePulseTime_);
	variables->ApplyValue("Player", "chargeEffectOffset", chargeEffectOffset_);
	variables->ApplyValue("Player", "chargeBallSize", chargeBallSize_);
	variables->ApplyValue("Player", "chargeBallGrowthTime", chargeBallGrowthTime_);
	variables->ApplyValue("Player", "chargeParticleOrbitSpeed", chargeParticleOrbitSpeed_);
	variables->ApplyValue("Player", "chargeCircleAlpha", chargeCircleAlpha_);
	variables->ApplyValue("Player", "chargeEffectFadeTime", chargeEffectFadeTime_);
	variables->ApplyValue("Player", "jumpRingTime", jumpRingTime_);
	variables->ApplyValue("Player", "jumpRingSize", jumpRingSize_);
	variables->ApplyValue("Player", "jumpRingAspect", jumpRingAspect_);
	variables->ApplyValue("Player", "jumpBillboardTilt", jumpBillboardTilt_);
	variables->ApplyValue("Player", "jumpSmokeLifeTime", jumpSmokeLifeTime_);
	variables->ApplyValue("Player", "jumpSmokeSize", jumpSmokeSize_);
	variables->ApplyValue("Player", "jumpSmokeSpeed", jumpSmokeSpeed_);
	variables->ApplyValue("Player", "jumpSmokeAlpha", jumpSmokeAlpha_);
	variables->ApplyValue("Player", "jumpSmokeCount", jumpSmokeCount_);
	jumpRingTime_ = (std::max)(jumpRingTime_, 0.01f);
	jumpRingSize_ = (std::max)(jumpRingSize_, 0.01f);
	jumpRingAspect_ = std::clamp(jumpRingAspect_, 0.1f, 1.0f);
	chargeEffectFadeTime_ = (std::max)(chargeEffectFadeTime_, 0.01f);
	jumpSmokeLifeTime_ = (std::max)(jumpSmokeLifeTime_, 0.01f);
	jumpSmokeSize_ = (std::max)(jumpSmokeSize_, 0.01f);
	jumpSmokeSpeed_ = (std::max)(jumpSmokeSpeed_, 0.0f);
	jumpSmokeAlpha_ = std::clamp(jumpSmokeAlpha_, 0.0f, 1.0f);
	jumpSmokeCount_ = std::clamp(jumpSmokeCount_, int32_t{0}, int32_t{64});
	chargeBallSize_ = (std::max)(chargeBallSize_, 0.01f);
	chargeBallGrowthTime_ = (std::max)(chargeBallGrowthTime_, 0.01f);
	chargeCircleAlpha_ = std::clamp(chargeCircleAlpha_, 0.0f, 1.0f);
	chargeParticleRadius_ = (std::max)(chargeParticleRadius_, 0.2f);
	chargeParticleLifeTime_ = (std::max)(chargeParticleLifeTime_, 0.05f);
	chargeParticleIntervalTime_ = (std::max)(chargeParticleIntervalTime_, 0.01f);
	chargeParticleSize_ = (std::max)(chargeParticleSize_, 0.005f);
	chargeCircleSize_ = (std::max)(chargeCircleSize_, 0.1f);
	chargeCirclePulseTime_ = (std::max)(chargeCirclePulseTime_, 0.05f);
	contactDamage_ = std::max(contactDamage_, int32_t{0});
	knockbackTime_ = std::max(knockbackTime_, 0.0f);
	invincibleTime_ = std::max(invincibleTime_, 0.0f);
	runSpeedLimit_ = (std::max)(runSpeedLimit_, 0.0f);
	chargeTime_ = (std::max)(chargeTime_, 0.0f);
	chargeJumpMultiplier_ = std::clamp(chargeJumpMultiplier_, 0.0f, 1.0f);
	chargeMoveMultiplier_ = std::clamp(chargeMoveMultiplier_, 0.0f, 1.0f);
	shotCooldownTime_ = (std::max)(shotCooldownTime_, 0.0f);
	bulletDamage_ = (std::max)(bulletDamage_, int32_t{ 0 });
	chargedBulletDamage_ = (std::max)(chargedBulletDamage_, int32_t{ 0 });
	bulletScale_ = (std::max)(bulletScale_, 0.01f);
	chargedBulletScale_ = (std::max)(chargedBulletScale_, 0.01f);
	modelRadius_ = (std::max)(modelRadius_, 0.01f);
	bodyScale_ = (std::max)(bodyScale_, 0.01f);
	armScale_ = (std::max)(armScale_, 0.01f);
	defeatBlinkTime_ = (std::max)(defeatBlinkTime_, 0.0f);
	defeatStopTime_ = (std::max)(defeatStopTime_, 0.0f);
	defeatBurstTime_ = (std::max)(defeatBurstTime_, 0.0f);
	armFollowResponse_ = (std::max)(armFollowResponse_, 0.0f);
	armMaxLag_ = (std::max)(armMaxLag_, 0.0f);
	armRecoilDistance_ = (std::max)(armRecoilDistance_, 0.0f);
	armRecoilTime_ = (std::max)(armRecoilTime_, 0.0f);
	armRecoilHoldTime_ = (std::max)(armRecoilHoldTime_, 0.0f);
	armRecoilReturnTime_ = (std::max)(armRecoilReturnTime_, 0.0f);
	PlayerBullet::ApplyGlobalVariables();
}



///=============================
///基本処理
///=============================

void Player::Initialize(BulletManager* bulletManager, const Vector3& position, float groundY) {
	damageParticles_.Initialize({1.0f, 0.35f, 0.12f, 1.0f});
	hp_ = kMaxHp;
	ApplyGlobalVariables();
	groundY_ = groundY;
	GetTransform() = {};

	GetTransform().translate = position;
	velocity_ = {};
	isOnGround_ = false;
	SetModel(ModelLoad("resources/Models/Player/Player.obj"));
	auto makeFlashModel = [](const Model& model) {
		Model flashModel = model;
		flashModel.SetTextureForAllSubMeshes(GetWhiteTexture1x1());
		for (size_t i = 0; i < flashModel.GetSubMeshCount(); ++i) {
			auto& material = flashModel.GetMaterial(i);
			material.color = {1.0f, 1.0f, 1.0f, 1.0f};
			material.enableLighting = false;
		}



		return flashModel;
	};

	invincibleFlashModel_ = makeFlashModel(GetModel());
	armModels_[0] = ModelLoad("resources/Models/Player/PlayerArmLeft.obj");
	armModels_[1] = ModelLoad("resources/Models/Player/PlayerArmRight.obj");
	for (size_t i = 0; i < armModels_.size(); ++i) {
		armFlashModels_[i] = makeFlashModel(armModels_[i]);
	}

	armRecoilTimer_ = 0.0f;
	armShotPoseRatio_ = 0.0f;

	bulletManager_ = bulletManager;
	chargeTimer_ = 0.0f;
	shotCooldownTimer_ = 0.0f;
	isCharging_ = false;
	canDoubleJump_ = true;
	chargeParticleTimer_ = 0.0f;
	chargeEffectTimer_ = 0.0f;
	chargeBallGrowthTimer_ = 0.0f;
	chargeCircleFadeTimer_ = 0.0f;
	chargeCirclePulseTimer_ = 0.0f;
	chargingBullet_.reset();
	chargeParticles_.Clear();
	Model particleModel = CreatePrimitiveModel(PrimitiveType::Sphere);
	particleModel.GetMaterial(0).enableLighting = false;
	chargeParticles_.SetModel(particleModel);
	chargeParticles_.SetIsBillboard(false);
	chargeCircle_ = CreatePrimitiveModel(PrimitiveType::Quad);
	chargeCircle_.SetTextureForAllSubMeshes(TextureLoad("resources/Textures/Effects/ChargeCircle.png"));
	auto& circleMaterial = chargeCircle_.GetMaterial(0);
	circleMaterial.enableLighting = false;
	circleMaterial.alphaMode = AlphaMode::kBlend;
	circleMaterial.blendMode = BlendMode::kAdd;
	jumpRingTimer_ = 0.0f;
	jumpSmoke_.Clear();
	jumpSmokeModel_ = CreatePrimitiveModel(PrimitiveType::Quad);
	jumpSmokeModel_.SetTextureForAllSubMeshes(TextureLoad("resources/Textures/Effects/SmokePuff.png"));
	auto& smokeMaterial = jumpSmokeModel_.GetMaterial(0);
	smokeMaterial.enableLighting = false;
	smokeMaterial.alphaMode = AlphaMode::kBlend;
	smokeMaterial.blendMode = BlendMode::kNormal;
	jumpRingModel_ = CreatePrimitiveModel(PrimitiveType::Quad);
	jumpRingModel_.SetTextureForAllSubMeshes(TextureLoad("resources/Textures/Effects/RingWhiteSharp.png"));
	auto& ringMaterial = jumpRingModel_.GetMaterial(0);
	ringMaterial.enableLighting = false;
	ringMaterial.alphaMode = AlphaMode::kBlend;
	ringMaterial.blendMode = BlendMode::kNormal;
	isDefeating_ = false;
	isExploded_ = false;
	defeatTimer_ = 0.0f;
	knockbackTimer_ = 0.0f;
	invincibleTimer_ = 0.0f;
	knockbackDirection_ = 1.0f;
	auto& collider = AddCollider(std::make_unique<SphereShape>(std::min(width_, height_) * 0.5f));
	collider.SetLayer(CollisionLayer_Player);
	collider.SetMask(CollisionLayer_Enemy | CollisionLayer_EnemyAttack);
	UpdateArms(true);
}

void Player::OnUpdate() {
	ApplyGlobalVariables();
	if (isDefeating_) {
		UpdateDefeat();
		DebugImGui();
		return;
	}

	armRecoilTimer_ = (std::max)(armRecoilTimer_ - GetDeltaTime(), 0.0f);
	knockbackTimer_ = std::max(knockbackTimer_ - GetDeltaTime(), 0.0f);
	jumpRingTimer_ = (std::max)(jumpRingTimer_ - GetDeltaTime(), 0.0f);
	jumpSmoke_.Update(GetDeltaTime());
	invincibleTimer_ = std::max(invincibleTimer_ - GetDeltaTime(), 0.0f);
	GetColliders().front()->SetSphereRadius(std::min(width_, height_) * 0.5f);
	frameMove_ = {};
	MoveInput();
	CorrectMovement();

	Rotation();
	Shot();
	UpdateArms();
	UpdateChargeEffect();

	DebugImGui();
}

void Player::OnDraw() {
	damageParticles_.Draw();
	if (isExploded_) {
		return;
	}

	const Transform modelTransform = GetBodyTransform();
	const bool isFlashing = invincibleTimer_ > 0.0f && invincibleBlinkIntervalTime_ > 0.0f && std::fmod(invincibleTimer_, invincibleBlinkIntervalTime_ * 2.0f) < invincibleBlinkIntervalTime_;
	if (isFlashing) {
		DrawModel(invincibleFlashModel_, modelTransform);
	} else {
		DrawModel(GetModel(), modelTransform);
	}

	const Vector3 bodyMovement = GetColliders().front()->GetWorldSphere().center - armBodyPosition_;
	for (size_t i = 0; i < armModels_.size(); ++i) {
		Transform transform = armTransforms_[i];
		transform.translate += bodyMovement;
		if (isFlashing) {
			DrawModel(armFlashModels_[i], transform);
		} else {
			DrawModel(armModels_[i], transform);
		}

	}

	DrawParticleEmitter(chargeParticles_);
	for (const Particle& particle : jumpSmoke_.GetParticles()) {
		Transform smokeTransform = particle.GetTransform();
		if (camera_) {
			smokeTransform.rotation = camera_->GetTransform().rotation * QuaternionMath::RotateX(jumpBillboardTilt_ * std::numbers::pi_v<float>) * smokeTransform.rotation;
		}

		jumpSmokeModel_.GetMaterial(0).color = particle.GetColor();
		DrawModel(jumpSmokeModel_, smokeTransform);
		smokeTransform.rotation *= QuaternionMath::RotateY(std::numbers::pi_v<float>);
		DrawModel(jumpSmokeModel_, smokeTransform);
	}

	if (jumpRingTimer_ > 0.0f && camera_) {
		const float t = std::clamp(1.0f - jumpRingTimer_ / jumpRingTime_, 0.0f, 1.0f);
		const float size = jumpRingSize_ * std::lerp(0.5f, 1.0f, Ease::OutQuad(t));
		for (int i = 0; i < 3; ++i) {
			const float ringSize = size * (1.0f - static_cast<float>(i) * 0.18f);
			Transform ringTransform;
			ringTransform.translate = jumpRingPosition_;
			ringTransform.rotation = camera_->GetTransform().rotation * QuaternionMath::RotateX(jumpBillboardTilt_ * std::numbers::pi_v<float>);
			ringTransform.scale = {ringSize, ringSize * jumpRingAspect_, 1.0f};
			jumpRingModel_.GetMaterial(0).color = {1.0f, 1.0f, 1.0f, 1.0f - Ease::InOutSine(t)};
			DrawModel(jumpRingModel_, ringTransform);
			ringTransform.rotation *= QuaternionMath::RotateY(std::numbers::pi_v<float>);
			DrawModel(jumpRingModel_, ringTransform);
		}

	}

	if (isCharging_) {
		chargingBullet_->OnDraw();
	}

	if (chargeCircleFadeTimer_ > 0.0f && camera_) {
		const float t = std::clamp(1.0f - chargeCircleFadeTimer_ / chargeEffectFadeTime_, 0.0f, 1.0f);
		const float size = chargeCircleSize_ * std::lerp(0.2f, 1.0f, Ease::OutQuad(t));
		Transform circleTransform;
		circleTransform.translate = chargeCirclePosition_ + QuaternionMath::RotateVector(camera_->GetTransform().rotation, {0.0f, 0.0f, -0.12f});
		circleTransform.rotation = camera_->GetTransform().rotation;
		circleTransform.scale = {size, size, 1.0f};
		chargeCircle_.GetMaterial(0).color.w = chargeCircleAlpha_ * (1.0f - t) * (1.0f - t);
		DrawModel(chargeCircle_, circleTransform);
	}

}

void Player::CancelActions() {
	GameSound::Stop(GameSound::Id::kCharge);
	velocity_ = {};
	frameMove_ = {};
	isCharging_ = false;
	chargeTimer_ = 0.0f;
	shotCooldownTimer_ = 0.0f;
	chargingBullet_.reset();
	armRecoilTimer_ = 0.0f;
	armShotPoseRatio_ = 0.0f;
	knockbackTimer_ = 0.0f;
	invincibleTimer_ = 0.0f;
	chargeParticles_.Clear();
	chargeCircleFadeTimer_ = 0.0f;
	chargeCirclePulseTimer_ = 0.0f;
	chargeParticleTimer_ = 0.0f;
	chargeEffectTimer_ = 0.0f;
	chargeBallGrowthTimer_ = 0.0f;
	jumpSmoke_.Clear();
	jumpRingTimer_ = 0.0f;
	GetTransform().rotation = QuaternionMath::LookRotation(GetFacingDirection(), {0.0f, 1.0f, 0.0f});
	UpdateArms(true);
}

void Player::StartDefeat() {
	CancelActions();
	isDefeating_ = true;
	isExploded_ = false;
	defeatTimer_ = 0.0f;
	hp_ = 0;
	knockbackTimer_ = knockbackTime_;
	invincibleTimer_ = defeatBlinkTime_;
}

void Player::UpdateDefeat() {
	defeatTimer_ += GetDeltaTime();
	if (defeatTimer_ < defeatBlinkTime_) {
		invincibleTimer_ = defeatBlinkTime_ - defeatTimer_;
		knockbackTimer_ = (std::max)(knockbackTimer_ - GetDeltaTime(), 0.0f);
		UpdateArms();
		UpdateChargeEffect();
		jumpSmoke_.Update(GetDeltaTime());
		jumpRingTimer_ = (std::max)(jumpRingTimer_ - GetDeltaTime(), 0.0f);
		return;
	}

	invincibleTimer_ = 0.0f;
	if (!isExploded_ && defeatTimer_ >= defeatBlinkTime_ + defeatStopTime_) {
		isExploded_ = true;
		damageParticles_.Emit(GetColliders().front()->GetWorldSphere().center, 1.4f);
		if (camera_) {
			camera_->StartShake(damageShakeTime_, damageShakeAmplitude_, damageShakeFrequency_);
		}

	}

}

void Player::OnCollision(const CollisionInfo& info) {
	if (!(info.other->GetLayer() & (CollisionLayer_Enemy | CollisionLayer_EnemyAttack)) || invincibleTimer_ > 0.0f || hp_ <= 0) {
		return;
	}

#ifdef NEMO_DEV_TOOLS
	if (!isHpLocked_) {
		hp_ = std::max(hp_ - contactDamage_, 0);
	}

#else
	hp_ = std::max(hp_ - contactDamage_, 0);
#endif
	if (camera_) {
		camera_->StartShake(damageShakeTime_, damageShakeAmplitude_, damageShakeFrequency_);
	}

	GameSound::Play(GameSound::Id::kDamage);
	damageParticles_.Emit(info.contactPoint, 1.4f);
	knockbackTimer_ = knockbackTime_;
	invincibleTimer_ = invincibleTime_;
	knockbackDirection_ = 1.0f;
	if (info.normal.x > 0.0f) {
		knockbackDirection_ = -1.0f;
	}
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

void Player::UpdateArms(bool isReset) {
	const Sphere body = GetColliders().front()->GetWorldSphere();
	const Transform bodyTransform = GetBodyTransform();
	const float followRate = 1.0f - std::exp(-armFollowResponse_ * GetDeltaTime());
	const float maxLag = armMaxLag_;
	const float moveRatio = std::clamp(std::abs(velocity_.x) / (std::max)(runSpeedLimit_, 0.001f), 0.0f, 1.0f);
	float shotPose = 0.0f;
	if (isCharging_) {
		shotPose = 1.0f;
	}

	armShotPoseRatio_ = std::lerp(armShotPoseRatio_, shotPose, followRate);
	const Quaternion shotRotation = QuaternionMath::LookRotation(GetFacingDirection(), {0.0f, 1.0f, 0.0f});

	for (size_t i = 0; i < armModels_.size(); ++i) {
		Transform& transform = armTransforms_[i];

		Vector3 target = body.center + QuaternionMath::RotateVector(bodyTransform.rotation, bodyOffset_ + armOffsets_[i] + armMoveOffsets_[i] * moveRatio);
		Quaternion targetRotation = bodyTransform.rotation * QuaternionMath::FromEuler((armRotations_[i] + armMoveRotations_[i] * moveRatio) * std::numbers::pi_v<float>);
		const Vector3 shotTarget = GetChargePosition() + QuaternionMath::RotateVector(shotRotation, armChargeOffsets_[i]);
		const Quaternion shotTargetRotation = shotRotation * QuaternionMath::FromEuler(armChargeRotations_[i] * std::numbers::pi_v<float>);
		if (armRecoilTimer_ > 0.0f && !isReset) {
			const float elapsed = armRecoilTime_ + armRecoilHoldTime_ + armRecoilReturnTime_ - armRecoilTimer_;
			const Vector3 recoilPosition = body.center + QuaternionMath::RotateVector(bodyTransform.rotation, armRecoilTargetTransforms_[i].translate);
			const Quaternion recoilRotation = bodyTransform.rotation * armRecoilTargetTransforms_[i].rotation;
			if (elapsed < armRecoilTime_) {
				const float progress = elapsed / armRecoilTime_;
				const Vector3 startPosition = body.center + QuaternionMath::RotateVector(bodyTransform.rotation, armRecoilStartTransforms_[i].translate);
				const Quaternion startRotation = bodyTransform.rotation * armRecoilStartTransforms_[i].rotation;
				transform.translate = Vector3Math::Lerp(startPosition, recoilPosition, progress);
				transform.rotation = QuaternionMath::Slerp(startRotation, recoilRotation, progress);
			} else {
				float progress = 1.0f;
				if (armRecoilReturnTime_ > 0.0f) {
					progress = std::clamp((elapsed - armRecoilTime_ - armRecoilHoldTime_) / armRecoilReturnTime_, 0.0f, 1.0f);
				}

				transform.translate = Vector3Math::Lerp(recoilPosition, target, progress);
				transform.rotation = QuaternionMath::Slerp(recoilRotation, targetRotation, progress);
			}

			transform.scale = bodyTransform.scale * armScale_;
			continue;
		}

		target = Vector3Math::Lerp(target, shotTarget, armShotPoseRatio_);
		targetRotation = QuaternionMath::Slerp(targetRotation, shotTargetRotation, armShotPoseRatio_);

		transform.scale = bodyTransform.scale * armScale_;
		if (isReset) {
			transform.translate = target;
			transform.rotation = targetRotation;
		} else {
			transform.translate += (body.center - armBodyPosition_) * armShotPoseRatio_;
			transform.translate = Vector3Math::Lerp(transform.translate, target, followRate);
			transform.rotation = QuaternionMath::Slerp(transform.rotation, targetRotation, followRate);
			// 姿勢の切り替え中は距離制限で手を瞬間移動させない。
			if (armShotPoseRatio_ < 0.001f) {
				const Vector3 lag = transform.translate - target;
				const float distance = Vector3Math::Length(lag);
				if (distance > maxLag) {
					transform.translate = target + lag * (maxLag / distance);
				}
			}
		}
	}

	armBodyPosition_ = body.center;
}

void Player::MoveInput() {
	const float deltaTime = GetDeltaTime();
	const bool isShotPressed = IsKeyPress(DIK_SPACE) || IsPadPress(PadButton::RightTrigger);
	float jumpMultiplier = 1.0f;
	float moveMultiplier = 1.0f;
	if (isShotPressed) {
		jumpMultiplier = chargeJumpMultiplier_;
		moveMultiplier = chargeMoveMultiplier_;
	}

	float moveInput = GetLeftStick().x;
	if (IsKeyPress(DIK_RIGHT) || IsKeyPress(DIK_D) || IsPadPress(PadButton::DPadRight)) {
		moveInput += 1.0f;
	}

	if (IsKeyPress(DIK_LEFT) || IsKeyPress(DIK_A) || IsPadPress(PadButton::DPadLeft)) {
		moveInput -= 1.0f;
	}

	velocity_.x = std::clamp(moveInput, -1.0f, 1.0f) * runSpeedLimit_ * moveMultiplier;
	const bool isJumpPressed = IsKeyTrigger(DIK_UP) || IsKeyTrigger(DIK_W) || IsPadTrigger(PadButton::A);

	if (isOnGround_) {
		if (isJumpPressed) {
			velocity_.y = jumpSpeed_ * jumpMultiplier;
			StartJumpEffect(false);
		}


	} else {
		if (isJumpPressed) {
			if (canDoubleJump_) {
				velocity_.y = doubleJumpSpeed_ * jumpMultiplier;
				canDoubleJump_ = false;
				StartJumpEffect(true);
			}
		}

		velocity_.y = std::max(velocity_.y - gravityAcceleration_ * deltaTime, -fallSpeedLimit_);
	}

	frameMove_ += velocity_ * deltaTime;

	if (velocity_.x > 0.0f) {
		dir_ = Dir::kRight;
	} else if (velocity_.x < 0.0f) {
		dir_ = Dir::kLeft;
	}
}

void Player::StartJumpEffect(bool isAirJump) {
	GameSound::Play(GameSound::Id::kJump);
	const Vector3 feet = GetTransform().translate - Vector3{0.0f, height_ * 0.5f, 0.0f};
	jumpSmoke_.GetTransform().translate = feet;
	auto& spawn = jumpSmoke_.GetSpawnSettings();
	spawn.localOffset = Vector3Parameter::Range({-0.2f, 0.05f, -0.1f}, {0.2f, 0.12f, 0.1f});
	spawn.velocity = Vector3Parameter::Range({-jumpSmokeSpeed_, jumpSmokeSpeed_ * 0.15f, -jumpSmokeSpeed_ * 0.2f}, {jumpSmokeSpeed_, jumpSmokeSpeed_ * 0.5f, jumpSmokeSpeed_ * 0.2f});
	spawn.lifetime = FloatParameter::Fixed(jumpSmokeLifeTime_);
	spawn.startScale = Vector3Parameter::Range({jumpSmokeSize_ * 0.7f, jumpSmokeSize_ * 0.7f, 1.0f}, {jumpSmokeSize_ * 1.2f, jumpSmokeSize_ * 1.2f, 1.0f});
	spawn.endScale = Vector3Parameter::Fixed({jumpSmokeSize_ * 2.2f, jumpSmokeSize_ * 2.2f, 1.0f});
	spawn.rotationEuler = Vector3Parameter::Range({0.0f, 0.0f, -std::numbers::pi_v<float>}, {0.0f, 0.0f, std::numbers::pi_v<float>});
	spawn.angularVelocity = Vector3Parameter::Range({0.0f, 0.0f, -0.5f}, {0.0f, 0.0f, 0.5f});
	spawn.startColor = Vector4Parameter::Fixed({0.65f, 0.75f, 0.8f, jumpSmokeAlpha_});
	spawn.endColor = Vector4Parameter::Fixed({0.65f, 0.75f, 0.8f, 0.0f});
	jumpSmoke_.Emit(static_cast<size_t>(jumpSmokeCount_));
	if (isAirJump) {
		jumpRingPosition_ = feet;
		jumpRingTimer_ = jumpRingTime_;
	}

}

void Player::Rotation() {
	const Vector3 direction = GetFacingDirection();
	Quaternion targetRotation = QuaternionMath::LookRotation(direction, Vector3(0.0f, 1.0f, 0.0f));
	const float rotateSpeed = rotationSpeed_ * std::numbers::pi_v<float>;
	GetTransform().rotation = QuaternionMath::RotateTowards(GetTransform().rotation, targetRotation, rotateSpeed * NemoEngine::GetDeltaTime());
}

void Player::Shot() {
	UpdateShot(IsKeyPress(DIK_SPACE) || IsPadPress(PadButton::RightTrigger), GetDeltaTime());
}

void Player::UpdateShot(bool isPressed, float deltaTime) {
	deltaTime = (std::max)(deltaTime, 0.0f);
	shotCooldownTimer_ = (std::max)(shotCooldownTimer_ - deltaTime, 0.0f);

	if (isPressed) {
		if (!isCharging_) {
			isCharging_ = true;
			GameSound::Play(GameSound::Id::kCharge, true);
			armRecoilTimer_ = 0.0f;
			chargeTimer_ = 0.0f;
			chargeBallGrowthTimer_ = 0.0f;
			chargeCircleFadeTimer_ = 0.0f;
			chargeCirclePulseTimer_ = 0.0f;
			chargingBullet_ = std::make_unique<PlayerBullet>();
			chargingBullet_->Initialize(GetChargePosition(), {}, bulletDamage_, chargeBallSize_ * bulletScale_, false);
			chargingBullet_->SetCamera(camera_);
		}

		if (isCharging_) {
			chargeTimer_ = (std::min)(chargeTimer_ + deltaTime, chargeTime_);
		}

		return;
	}

	if (!isCharging_ || shotCooldownTimer_ > 0.0f) {
		return;
	}

	FireBullet(chargeTimer_ >= chargeTime_);
	isCharging_ = false;
	chargeTimer_ = 0.0f;
}

void Player::FireBullet(bool isCharged) {
	GameSound::Stop(GameSound::Id::kCharge);
	if (isCharged) {
		GameSound::Play(GameSound::Id::kChargeShot);
	} else {
		GameSound::Play(GameSound::Id::kShot);
	}

	if (isCharged) {
		armRecoilTimer_ = armRecoilTime_ + armRecoilHoldTime_ + armRecoilReturnTime_;
		armShotPoseRatio_ = 0.0f;
		const Sphere body = GetColliders().front()->GetWorldSphere();
		const Quaternion inverseRotation = QuaternionMath::Inverse(GetBodyTransform().rotation);
		const Quaternion shotRotation = QuaternionMath::LookRotation(GetFacingDirection(), {0.0f, 1.0f, 0.0f});
		for (size_t i = 0; i < armTransforms_.size(); ++i) {
			armRecoilStartTransforms_[i].translate = QuaternionMath::RotateVector(inverseRotation, armTransforms_[i].translate - body.center);
			armRecoilStartTransforms_[i].rotation = inverseRotation * armTransforms_[i].rotation;
			const Vector3 recoilPosition = GetChargePosition() + QuaternionMath::RotateVector(shotRotation, armChargeOffsets_[i] + armRecoilOffsets_[i]) - GetFacingDirection() * armRecoilDistance_;
			armRecoilTargetTransforms_[i].translate = QuaternionMath::RotateVector(inverseRotation, recoilPosition - body.center);
			armRecoilTargetTransforms_[i].rotation = inverseRotation * shotRotation * QuaternionMath::FromEuler(armChargeRotations_[i] * std::numbers::pi_v<float>);
		}

	}

	const Vector3 velocity = GetFacingDirection() * bulletSpeed_;
	const int32_t damage = isCharged ? chargedBulletDamage_ : bulletDamage_;
	chargingBullet_->GetTransform().translate = GetChargePosition();
	chargingBullet_->Launch(velocity, damage, isCharged);
	bulletManager_->AddPlayerBullet(std::move(chargingBullet_));
	shotCooldownTimer_ = shotCooldownTime_;
}

void Player::UpdateChargeEffect() {
	const float deltaTime = GetDeltaTime();
	chargeParticles_.Update(deltaTime);
	chargeCircleFadeTimer_ = (std::max)(chargeCircleFadeTimer_ - deltaTime, 0.0f);
	if (!isCharging_) {
		chargeParticleTimer_ = 0.0f;
		if (chargeCircleFadeTimer_ > 0.0f) {
			chargeEffectTimer_ += deltaTime;
		} else {
			chargeEffectTimer_ = 0.0f;
		}

		return;
	}

	const Vector3 position = GetChargePosition();
	if (chargeTimer_ >= chargeTime_) {
		if (chargeBallGrowthTimer_ == 0.0f) {
			chargeCirclePulseTimer_ = 0.0f;
			chargeCircleFadeTimer_ = chargeEffectFadeTime_;
		} else {
			chargeCirclePulseTimer_ += deltaTime;
			if (chargeCirclePulseTimer_ >= chargeCirclePulseTime_) {
				chargeCirclePulseTimer_ = std::fmod(chargeCirclePulseTimer_, chargeCirclePulseTime_);
				chargeCircleFadeTimer_ = (std::max)(chargeEffectFadeTime_ - chargeCirclePulseTimer_, 0.0f);
			}
		}

		chargeBallGrowthTimer_ = (std::min)(chargeBallGrowthTimer_ + deltaTime, chargeBallGrowthTime_);
		chargeCirclePosition_ = position;
	}

	const float t = std::clamp(chargeBallGrowthTimer_ / chargeBallGrowthTime_, 0.0f, 1.0f);
	const float eased = Ease::OutCubic(t);
	const float ballSize = chargeBallSize_ * (bulletScale_ + (chargedBulletScale_ - bulletScale_) * eased);
	chargingBullet_->GetTransform().translate = position;
	chargingBullet_->GetTransform().scale = {ballSize, ballSize, ballSize};
	if (chargeEffectTimer_ == 0.0f) {
		previousChargePosition_ = position;
	}

	chargeEffectTimer_ += deltaTime;
	chargeParticles_.GetTransform().translate = position;
	const Quaternion rotation = QuaternionMath::RotateZ(chargeParticleOrbitSpeed_ * std::numbers::pi_v<float> * deltaTime);
	for (Particle& particle : chargeParticles_.GetParticles()) {
		const float remainingTime = particle.GetLifetime() - particle.GetElapsedTime();
		const float shrink = remainingTime / (remainingTime + deltaTime);
		const Vector3 offset = particle.GetTransform().translate - previousChargePosition_;
		particle.GetTransform().translate = position + QuaternionMath::RotateVector(rotation, offset) * shrink;
	}

	previousChargePosition_ = position;
	const float ratio = GetChargeRatio();
	chargeParticleTimer_ += deltaTime * (0.6f + ratio * 0.8f);
	while (chargeParticleTimer_ >= chargeParticleIntervalTime_) {
		chargeParticleTimer_ -= chargeParticleIntervalTime_;
		const float angle = Random(0.0f, 2.0f * std::numbers::pi_v<float>);
		const Vector3 offset{std::cos(angle) * chargeParticleRadius_, std::sin(angle) * chargeParticleRadius_, Random(-0.2f, 0.2f)};
		auto& spawn = chargeParticles_.GetSpawnSettings();
		spawn.localOffset = Vector3Parameter::Fixed(offset);
		spawn.velocity = Vector3Parameter::Fixed({});
		spawn.lifetime = FloatParameter::Fixed(chargeParticleLifeTime_);
		spawn.startScale = Vector3Parameter::Fixed({chargeParticleSize_, chargeParticleSize_, chargeParticleSize_});
		spawn.endScale = Vector3Parameter::Fixed({});
		spawn.startColor = Vector4Parameter::Fixed({0.3f, 0.9f, 1.0f, 0.8f});
		spawn.endColor = Vector4Parameter::Fixed({0.7f, 1.0f, 1.0f, 0.0f});
		chargeParticles_.Emit(1);
	}

}


void Player::CorrectMovement() {
	GetTransform().translate += frameMove_;
	const float standingY = groundY_ + height_ * 0.5f;
	if (GetTransform().translate.y <= standingY && velocity_.y <= 0.0f) {
		GetTransform().translate.y = standingY;
		velocity_.y = 0.0f;
		isOnGround_ = true;
		canDoubleJump_ = true;
	} else {
		isOnGround_ = false;
	}
}


void Player::DebugImGui() {
#ifdef USE_IMGUI
	auto* variables = GetGlobalVariables();
	if (ImGui::Begin("Player")) {
		ImGui::Text("Position: %.2f, %.2f, %.2f", GetTransform().translate.x, GetTransform().translate.y, GetTransform().translate.z);
		ImGui::Text("Invincible: %.2f / Knockback: %.2f", invincibleTimer_, knockbackTimer_);
		if (ImGui::CollapsingHeader("Defeat")) {
			if (ImGui::DragFloat("Blink Time", &defeatBlinkTime_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "defeatBlinkTime", defeatBlinkTime_);
			}

			if (ImGui::DragFloat("Stop Time", &defeatStopTime_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "defeatStopTime", defeatStopTime_);
			}

			if (ImGui::DragFloat("Burst Wait Time", &defeatBurstTime_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "defeatBurstTime", defeatBurstTime_);
			}

		}

		if (ImGui::CollapsingHeader("Body / Arms")) {
			ImGui::TextUnformatted("Offsets and distances use world units. Rotations use PI units.");
			ImGui::TextUnformatted("Rest offsets: body local X/Y/Z. Charge offsets: relative to charge ball.");
			ImGui::Text("Collider Radius: %.3f", GetColliders().front()->GetWorldSphere().radius);
			if (ImGui::DragFloat("Model Radius", &modelRadius_, 0.01f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "modelRadius", modelRadius_);
			}

			if (ImGui::DragFloat("Body Scale", &bodyScale_, 0.01f, 0.1f, 3.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "bodyScale", bodyScale_);
			}

			if (ImGui::DragFloat("Arm Scale", &armScale_, 0.01f, 0.1f, 3.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "armScale", armScale_);
			}

			if (ImGui::DragFloat("Follow Response", &armFollowResponse_, 0.01f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "armFollowResponse", armFollowResponse_);
			}

			if (ImGui::DragFloat("Max Lag", &armMaxLag_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "armMaxLag", armMaxLag_);
			}

			if (ImGui::DragFloat("Charged Shot Recoil", &armRecoilDistance_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "armRecoilDistance", armRecoilDistance_);
			}

			if (ImGui::DragFloat("Recoil Time", &armRecoilTime_, 0.01f, 0.0f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "armRecoilTime", armRecoilTime_);
			}

			if (ImGui::DragFloat("Recoil Hold Time", &armRecoilHoldTime_, 0.01f, 0.0f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "armRecoilHoldTime", armRecoilHoldTime_);
			}

			if (ImGui::DragFloat("Recoil Return Time", &armRecoilReturnTime_, 0.01f, 0.0f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "armRecoilReturnTime", armRecoilReturnTime_);
			}

			if (ImGui::DragFloat3("Body Offset", &bodyOffset_.x, 0.01f)) {
				variables->SetValue("Player", "bodyOffset", bodyOffset_);
			}

			const std::array<const char*, 2> names = {"Left Arm", "Right Arm"};
			const std::array<std::string, 2> prefixes = {"leftArm", "rightArm"};
			for (size_t i = 0; i < armModels_.size(); ++i) {
				if (ImGui::TreeNode(names[i])) {
					if (ImGui::DragFloat3("Rest Offset", &armOffsets_[i].x, 0.01f)) {
						variables->SetValue("Player", prefixes[i] + "Offset", armOffsets_[i]);
					}

					if (ImGui::DragFloat3("Rest Rotation (x PI)", &armRotations_[i].x, 0.01f)) {
						variables->SetValue("Player", prefixes[i] + "Rotation", armRotations_[i]);
					}

					if (ImGui::DragFloat3("Charge Offset", &armChargeOffsets_[i].x, 0.01f)) {
						variables->SetValue("Player", prefixes[i] + "ChargeOffset", armChargeOffsets_[i]);
					}

					if (ImGui::DragFloat3("Charge Rotation (x PI)", &armChargeRotations_[i].x, 0.01f)) {
						variables->SetValue("Player", prefixes[i] + "ChargeRotation", armChargeRotations_[i]);
					}

					if (ImGui::DragFloat3("Move Offset (added)", &armMoveOffsets_[i].x, 0.01f)) {
						variables->SetValue("Player", prefixes[i] + "MoveOffset", armMoveOffsets_[i]);
					}

					if (ImGui::DragFloat3("Move Rotation (added, x PI)", &armMoveRotations_[i].x, 0.01f)) {
						variables->SetValue("Player", prefixes[i] + "MoveRotation", armMoveRotations_[i]);
					}

					if (ImGui::DragFloat3("Recoil Offset (added)", &armRecoilOffsets_[i].x, 0.01f)) {
						variables->SetValue("Player", prefixes[i] + "RecoilOffset", armRecoilOffsets_[i]);
					}

					ImGui::TreePop();
				}

			}
		}

		if (ImGui::CollapsingHeader("Movement")) {
			if (ImGui::DragFloat("Width", &width_, 0.01f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "width", width_);
			}

			if (ImGui::DragFloat("Height", &height_, 0.01f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "height", height_);
			}

			if (ImGui::DragFloat("Run Speed Limit", &runSpeedLimit_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "runSpeedLimit", runSpeedLimit_);
			}

			if (ImGui::DragFloat("Gravity Acceleration", &gravityAcceleration_, 0.1f, 0.0f, 200.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "gravityAcceleration", gravityAcceleration_);
			}

			if (ImGui::DragFloat("Fall Speed Limit", &fallSpeedLimit_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "fallSpeedLimit", fallSpeedLimit_);
			}

			if (ImGui::DragFloat("Jump Speed", &jumpSpeed_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "jumpSpeed", jumpSpeed_);
			}

			if (ImGui::DragFloat("Double Jump Speed", &doubleJumpSpeed_, 0.1f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "doubleJumpSpeed", doubleJumpSpeed_);
			}

			if (ImGui::DragFloat("Rotation Speed (x PI/s)", &rotationSpeed_, 0.01f, 0.0f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "rotationSpeed", rotationSpeed_);
			}

		}

		if (ImGui::CollapsingHeader("Shot")) {
			if (ImGui::DragFloat("Bullet Speed", &bulletSpeed_, 0.1f, 0.0f, 200.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "bulletSpeed", bulletSpeed_);
			}

			if (ImGui::DragFloat("Charge Move Multiplier", &chargeMoveMultiplier_, 0.01f, 0.0f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeMoveMultiplier", chargeMoveMultiplier_);
			}

			if (ImGui::DragFloat("Charge Jump Multiplier", &chargeJumpMultiplier_, 0.01f, 0.0f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeJumpMultiplier", chargeJumpMultiplier_);
			}

			if (ImGui::DragFloat("Charge Time", &chargeTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeTime", chargeTime_);
			}

			if (ImGui::DragFloat("Shot Cooldown Time", &shotCooldownTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "shotCooldownTime", shotCooldownTime_);
			}

			if (ImGui::DragFloat("Bullet Scale", &bulletScale_, 0.01f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "bulletScale", bulletScale_);
			}

			if (ImGui::DragFloat("Charged Bullet Scale", &chargedBulletScale_, 0.01f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargedBulletScale", chargedBulletScale_);
			}

			if (ImGui::DragInt("Uncharged Bullet Damage", &bulletDamage_, 1.0f, 0, 100, "%d", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "bulletDamage", bulletDamage_);
			}

			if (ImGui::DragInt("Charged Bullet Damage", &chargedBulletDamage_, 1.0f, 0, 100, "%d", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargedBulletDamage", chargedBulletDamage_);
			}

		}

		if (ImGui::CollapsingHeader("Jump Effects")) {
			if (ImGui::DragFloat("Ring Time", &jumpRingTime_, 0.01f, 0.01f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "jumpRingTime", jumpRingTime_);
			}

			if (ImGui::DragFloat("Ring Size", &jumpRingSize_, 0.05f, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "jumpRingSize", jumpRingSize_);
			}

			if (ImGui::DragFloat("Ring Aspect", &jumpRingAspect_, 0.01f, 0.1f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "jumpRingAspect", jumpRingAspect_);
			}

			if (ImGui::DragFloat("Billboard Tilt (x PI)", &jumpBillboardTilt_, 0.01f, -0.45f, 0.45f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "jumpBillboardTilt", jumpBillboardTilt_);
			}

			if (ImGui::DragFloat("Smoke Life Time", &jumpSmokeLifeTime_, 0.01f, 0.01f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "jumpSmokeLifeTime", jumpSmokeLifeTime_);
			}

			if (ImGui::DragFloat("Smoke Size", &jumpSmokeSize_, 0.01f, 0.01f, 3.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "jumpSmokeSize", jumpSmokeSize_);
			}

			if (ImGui::DragFloat("Smoke Speed", &jumpSmokeSpeed_, 0.05f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "jumpSmokeSpeed", jumpSmokeSpeed_);
			}

			if (ImGui::DragFloat("Smoke Alpha", &jumpSmokeAlpha_, 0.01f, 0.0f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "jumpSmokeAlpha", jumpSmokeAlpha_);
			}

			if (ImGui::DragInt("Smoke Count", &jumpSmokeCount_, 1.0f, 0, 64, "%d", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "jumpSmokeCount", jumpSmokeCount_);
			}

		}

		if (ImGui::CollapsingHeader("Charge Effects")) {
			if (ImGui::DragFloat3("Ball Offset (forward / up / Z)", &chargeEffectOffset_.x, 0.01f)) {
				variables->SetValue("Player", "chargeEffectOffset", chargeEffectOffset_);
			}

			if (ImGui::DragFloat("Ball Size Multiplier", &chargeBallSize_, 0.01f, 0.01f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeBallSize", chargeBallSize_);
			}

			if (ImGui::DragFloat("Ball Growth Time", &chargeBallGrowthTime_, 0.01f, 0.01f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeBallGrowthTime", chargeBallGrowthTime_);
			}

			if (ImGui::DragFloat("Particle Orbit Speed (x PI/s)", &chargeParticleOrbitSpeed_, 0.05f)) {
				variables->SetValue("Player", "chargeParticleOrbitSpeed", chargeParticleOrbitSpeed_);
			}

			if (ImGui::DragFloat("Release Fade Time", &chargeEffectFadeTime_, 0.01f, 0.01f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeEffectFadeTime", chargeEffectFadeTime_);
			}

			if (ImGui::DragFloat("Circle Alpha", &chargeCircleAlpha_, 0.01f, 0.0f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeCircleAlpha", chargeCircleAlpha_);
			}

			if (ImGui::DragFloat("Particle Radius", &chargeParticleRadius_, 0.01f, 0.2f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeParticleRadius", chargeParticleRadius_);
			}

			if (ImGui::DragFloat("Particle Life Time", &chargeParticleLifeTime_, 0.01f, 0.05f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeParticleLifeTime", chargeParticleLifeTime_);
			}

			if (ImGui::DragFloat("Particle Interval Time", &chargeParticleIntervalTime_, 0.005f, 0.01f, 0.5f, "%.3f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeParticleIntervalTime", chargeParticleIntervalTime_);
			}

			if (ImGui::DragFloat("Particle Size", &chargeParticleSize_, 0.005f, 0.005f, 0.5f, "%.3f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeParticleSize", chargeParticleSize_);
			}

			if (ImGui::DragFloat("Circle Size", &chargeCircleSize_, 0.01f, 0.1f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeCircleSize", chargeCircleSize_);
			}

			if (ImGui::DragFloat("Circle Pulse Time", &chargeCirclePulseTime_, 0.01f, 0.05f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "chargeCirclePulseTime", chargeCirclePulseTime_);
			}

		}

		if (ImGui::CollapsingHeader("Damage")) {
			if (ImGui::DragFloat("Damage Shake Time", &damageShakeTime_, 0.01f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "damageShakeTime", damageShakeTime_);
			}

			if (ImGui::DragFloat3("Damage Shake Amplitude", &damageShakeAmplitude_.x, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "damageShakeAmplitude", damageShakeAmplitude_);
			}

			if (ImGui::DragFloat("Damage Shake Frequency", &damageShakeFrequency_, 0.01f, 0.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "damageShakeFrequency", damageShakeFrequency_);
			}


			if (ImGui::DragInt("Box Contact Damage", &contactDamage_, 1.0f, 0, 100, "%d", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "contactDamage", contactDamage_);
			}

			if (ImGui::DragFloat("Knockback Time", &knockbackTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "knockbackTime", knockbackTime_);
			}

			if (ImGui::DragFloat("Knockback Angle (x PI)", &knockbackAngle_, 0.01f, 0.0f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "knockbackAngle", knockbackAngle_);
			}

			if (ImGui::DragFloat("Invincible Time", &invincibleTime_, 0.01f, 0.0f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "invincibleTime", invincibleTime_);
			}

		}

		if (ImGui::CollapsingHeader("Invincible Blink")) {
			if (ImGui::DragFloat("Blink Interval Time", &invincibleBlinkIntervalTime_, 0.01f, 0.01f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
				variables->SetValue("Player", "invincibleBlinkIntervalTime", invincibleBlinkIntervalTime_);
			}
		}

		PlayerBullet::DebugImGui();
		if (ImGui::Button("Save Player")) {
			variables->SaveFile("Player");
		}
	}

	ImGui::End();
#endif
}

///=========================
/// ヘルパー
///=========================

Transform Player::GetBodyTransform() const {
	const Sphere body = GetColliders().front()->GetWorldSphere();
	Transform transform = GetTransform();
	if (knockbackTimer_ > 0.0f && knockbackTime_ > 0.0f) {
		const float angle = knockbackDirection_ * knockbackAngle_ * std::numbers::pi_v<float> * (knockbackTimer_ / knockbackTime_);
		transform.rotation = QuaternionMath::RotateZ(angle) * transform.rotation;
	}

	// 見た目のサイズはコライダー半径から独立させる。
	const float scale = modelRadius_ * 2.0f / 79.709145f * bodyScale_;
	transform.scale = {scale, scale, scale};
	transform.translate = body.center + QuaternionMath::RotateVector(transform.rotation, bodyOffset_ - Vector3{0.0f, 16.452145f, -0.3790865f} * scale);
	return transform;
}

NemoEngine::Vector3 Player::GetFacingDirection() const {
	return dir_ == Dir::kRight ? NemoEngine::Vector3{ 1.0f, 0.0f, 0.0f } : NemoEngine::Vector3{ -1.0f, 0.0f, 0.0f };
}

Vector3 Player::GetChargePosition() const {
	return GetTransform().translate + GetFacingDirection() * chargeEffectOffset_.x + Vector3{0.0f, chargeEffectOffset_.y, chargeEffectOffset_.z};
}
