#include "BossHands.h"
#include "Engine/Utility/Easing/Easing.h"
#include <algorithm>
#include <cassert>
#include <cmath>

using namespace NemoEngine;

void BossHands::Initialize(GameObject* owner, Model* rightHandModel, Model* leftHandModel, float radius) {
	models_[0] = rightHandModel;
	models_[1] = leftHandModel;
	for (Hand& hand : hands_) {
		hand.transform = Transform::Identity();
		hand.transform.scale = { radius, radius, radius };
		hand.attackCollider.SetOwner(owner);
		hand.attackCollider.SetShape(std::make_unique<SphereShape>(radius));
		hand.attackCollider.SetLayer(CollisionLayer_BossAttack);
		hand.attackCollider.SetMask(CollisionLayer_PlayerHit);
		hand.attackCollider.SetEnabled(false);
		hand.bodyCollider.SetOwner(owner);
		hand.bodyCollider.SetShape(std::make_unique<SphereShape>(radius));
		hand.bodyCollider.SetLayer(CollisionLayer_BossHand);
		hand.bodyCollider.SetMask(CollisionLayer_Player | CollisionLayer_BossBody);
		hand.bodyCollider.SetEnabled(false);
	}

}

void BossHands::Draw(bool isBossActive) const {
	if (!isBossActive || !isVisible_) {
		return;
	}

	for (size_t i = 0; i < kHandCount; ++i) {
		DrawModel(*models_[i], hands_[i].transform);
	}

}

void BossHands::UpdateColliders(const Vector3& bossPosition, float radius) {
	for (Hand& hand : hands_) {
		hand.transform.scale = { radius, radius, radius };
		hand.attackCollider.SetSphereRadius(radius);
		hand.bodyCollider.SetSphereRadius(radius);
		hand.attackCollider.SetOffset(hand.transform.translate - bossPosition);
		hand.bodyCollider.SetOffset(hand.transform.translate - bossPosition);
	}

}

void BossHands::UpdateFormation(
	const Transform& bossTransform,
	const Transform& headTransform,
	float minimumHeight,
	float headHeightOffset,
	float followSpeed,
	float rotationSpeed,
	float idleYawOffset,
	float radius,
	float deltaTime,
	bool isAttackRunning,
	size_t attackingHandIndex) {
	for (size_t i = 0; i < kHandCount; ++i) {
		Hand& hand = hands_[i];
		if (hand.isEntering || hand.isReturning || hand.isFalling || hand.isFallen || (isAttackRunning && i == attackingHandIndex)) {
			continue;
		}

		hand.homePosition = GetHomePosition(i, bossTransform, headTransform, minimumHeight, headHeightOffset);
		const float followT = 1.0f - std::exp(-followSpeed * deltaTime);
		hand.transform.translate = Vector3Math::Lerp(hand.transform.translate, hand.homePosition, followT);
		SmoothRotation(hand.transform, GetIdleRotation(i, bossTransform, idleYawOffset), rotationSpeed, deltaTime);
	}

	UpdateColliders(bossTransform.translate, radius);
}

void BossHands::StartEntrance(
	const Transform& bossTransform,
	const Transform& headTransform,
	float minimumHeight,
	float headHeightOffset,
	float entranceDistance,
	float entranceHeight) {
	isEntranceActive_ = true;
	isVisible_ = true;
	entranceTimer_ = 0.0f;
	for (size_t i = 0; i < kHandCount; ++i) {
		Hand& hand = hands_[i];
		hand.isEntering = true;
		hand.isReturning = false;
		hand.homePosition = GetHomePosition(i, bossTransform, headTransform, minimumHeight, headHeightOffset);
		Vector3 outward = hand.homePosition - bossTransform.translate;
		outward.y = 0.0f;
		outward = Vector3Math::NormalizeWithFallback(outward, { i == 0 ? -1.0f : 1.0f, 0.0f, 0.0f });
		hand.entranceStartPosition = hand.homePosition + outward * entranceDistance;
		hand.entranceStartPosition.y += entranceHeight;
		hand.transform.translate = hand.entranceStartPosition;
		hand.transform.rotation = GetFacingRotation(hand.homePosition - hand.entranceStartPosition, bossTransform);
		hand.attackCollider.SetEnabled(false);
	}

}

void BossHands::CancelEntrance() {
	isEntranceActive_ = false;
	for (Hand& hand : hands_) {
		hand.isEntering = false;
	}

}

bool BossHands::UpdateEntrance(
	const Transform& bossTransform,
	const Transform& headTransform,
	float minimumHeight,
	float headHeightOffset,
	float entranceTime,
	float rotationSpeed,
	float idleYawOffset,
	float deltaTime) {
	if (!isEntranceActive_) {
		return false;
	}

	entranceTimer_ += deltaTime;
	const float t = std::clamp(entranceTimer_ / (std::max)(entranceTime, 0.01f), 0.0f, 1.0f);
	const float easeOut = Ease::OutCubic(t);
	for (size_t i = 0; i < kHandCount; ++i) {
		Hand& hand = hands_[i];
		hand.homePosition = GetHomePosition(i, bossTransform, headTransform, minimumHeight, headHeightOffset);
		hand.transform.translate = Vector3Math::Lerp(hand.entranceStartPosition, hand.homePosition, easeOut);
		SmoothRotation(hand.transform, GetIdleRotation(i, bossTransform, idleYawOffset), rotationSpeed, deltaTime);
	}

	if (t < 1.0f) {
		return false;
	}

	isEntranceActive_ = false;
	for (Hand& hand : hands_) {
		hand.isEntering = false;
		hand.transform.translate = hand.homePosition;
	}

	return true;
}

void BossHands::StartReturn() {
	for (size_t i = 0; i < kHandCount; ++i) {
		StartReturn(i);
	}

}

void BossHands::StartReturn(size_t handIndex) {
	assert(handIndex < kHandCount);
	Hand& hand = hands_[handIndex];
	hand.isFalling = false;
	hand.isFallen = false;
	hand.isReturning = true;
	hand.attackCollider.SetEnabled(false);
}

void BossHands::UpdateReturn(
	const Transform& bossTransform,
	const Transform& headTransform,
	float minimumHeight,
	float headHeightOffset,
	float returnSpeed,
	float rotationSpeed,
	float idleYawOffset,
	float radius,
	float deltaTime) {
	for (size_t i = 0; i < kHandCount; ++i) {
		Hand& hand = hands_[i];
		if (!hand.isReturning || hand.isFalling) {
			continue;
		}

		hand.homePosition = GetHomePosition(i, bossTransform, headTransform, minimumHeight, headHeightOffset);
		const Vector3 toHome = hand.homePosition - hand.transform.translate;
		const float distance = Vector3Math::Length(toHome);
		const float moveDistance = returnSpeed * deltaTime;
		if (distance <= moveDistance || distance <= 0.0001f) {
			hand.transform.translate = hand.homePosition;
			hand.isReturning = false;
		} else {
			hand.transform.translate += toHome * (moveDistance / distance);
		}

		SmoothRotation(hand.transform, GetIdleRotation(i, bossTransform, idleYawOffset), rotationSpeed, deltaTime);
	}

	UpdateColliders(bossTransform.translate, radius);
}

void BossHands::StartFall() {
	for (Hand& hand : hands_) {
		hand.isReturning = false;
		hand.isFalling = true;
		hand.isFallen = false;
		hand.fallVelocity = {};
		hand.attackCollider.SetEnabled(false);
	}

}

void BossHands::UpdateFall(float gravity, float groundHeight, float deltaTime) {
	for (Hand& hand : hands_) {
		if (!hand.isFalling) {
			continue;
		}

		hand.fallVelocity.y += gravity * deltaTime;
		hand.transform.translate += hand.fallVelocity * deltaTime;
		if (hand.transform.translate.y <= groundHeight) {
			hand.transform.translate.y = groundHeight;
			hand.fallVelocity = {};
			hand.isFalling = false;
			hand.isFallen = true;
		}

	}

}

void BossHands::ResetToHome(
	const Transform& bossTransform,
	const Transform& headTransform,
	float minimumHeight,
	float headHeightOffset) {
	for (size_t i = 0; i < kHandCount; ++i) {
		Hand& hand = hands_[i];
		hand.isFalling = false;
		hand.isFallen = false;
		hand.isReturning = false;
		hand.fallVelocity = {};
		hand.homePosition = GetHomePosition(i, bossTransform, headTransform, minimumHeight, headHeightOffset);
		hand.transform.translate = hand.homePosition;
	}

}

Vector3 BossHands::GetHomePosition(
	size_t handIndex,
	const Transform& bossTransform,
	const Transform& headTransform,
	float minimumHeight,
	float headHeightOffset) const {
	assert(handIndex < kHandCount);
	const float headHeight = headTransform.translate.y - bossTransform.translate.y;
	const float handHeight = (std::max)(minimumHeight, headHeight - headHeightOffset);
	const Vector3 localOffset = { handIndex == 0 ? -3.5f : 3.5f, handHeight, 0.0f };
	return bossTransform.translate + QuaternionMath::RotateVector(bossTransform.rotation, localOffset);
}

Quaternion BossHands::GetIdleRotation(size_t handIndex, const Transform& bossTransform, float yawOffset) const {
	assert(handIndex < kHandCount);
	const float handYawOffset = handIndex == 0 ? yawOffset : -yawOffset;
	return bossTransform.rotation * QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, handYawOffset);
}

Quaternion BossHands::GetFacingRotation(const Vector3& direction, const Transform& bossTransform) const {
	Vector3 horizontalDirection = direction;
	horizontalDirection.y = 0.0f;
	if (Vector3Math::LengthSq(horizontalDirection) <= 0.0001f) {
		return bossTransform.rotation;
	}

	return QuaternionMath::LookRotation(-Vector3Math::Normalize(horizontalDirection), { 0.0f, 1.0f, 0.0f });
}

void BossHands::SmoothRotation(Transform& transform, const Quaternion& targetRotation, float speed, float deltaTime) const {
	const float rotationT = 1.0f - std::exp(-speed * deltaTime);
	transform.rotation = QuaternionMath::Slerp(transform.rotation, targetRotation, rotationT);
}

std::array<Collider*, BossHands::kHandCount> BossHands::GetAttackColliders() {
	std::array<Collider*, kHandCount> colliders{};
	for (size_t i = 0; i < kHandCount; ++i) {
		colliders[i] = &hands_[i].attackCollider;
	}

	return colliders;
}

std::array<Collider*, BossHands::kHandCount> BossHands::GetBodyColliders() {
	std::array<Collider*, kHandCount> colliders{};
	for (size_t i = 0; i < kHandCount; ++i) {
		colliders[i] = &hands_[i].bodyCollider;
	}

	return colliders;
}
