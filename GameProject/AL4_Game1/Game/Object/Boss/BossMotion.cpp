#include "BossMotion.h"
#include "Box.h"
#include <algorithm>
#include <cmath>
#include <numbers>

using namespace NemoEngine;

float BossMotion::Wave(float amplitude, float periodTime, float elapsedTimer, float phase) {
	if (periodTime <= 0.0f) {
		return 0.0f;
	}

	return amplitude * std::sin((2.0f * elapsedTimer / periodTime + phase) * std::numbers::pi_v<float>);
}

float BossMotion::GetProgress(float motionTime, float motionTimer, EaseSelect easing) {
	if (motionTime <= 0.0f || motionTimer >= motionTime) {
		return 1.0f;
	}

	if (motionTimer <= 0.0f) {
		return 0.0f;
	}

	return Easing(easing.type, easing.mode).Evaluate(std::clamp(motionTimer / motionTime, 0.0f, 1.0f));
}

float BossMotion::Lerp(float start, float target, float motionTime, float motionTimer, EaseSelect easing) {
	return std::lerp(start, target, GetProgress(motionTime, motionTimer, easing));
}

Vector3 BossMotion::Lerp(const Vector3& start, const Vector3& target, float motionTime, float motionTimer, EaseSelect easing) {
	return Vector3Math::Lerp(start, target, GetProgress(motionTime, motionTimer, easing));
}

Quaternion BossMotion::Slerp(const Quaternion& start, const Quaternion& target, float motionTime, float motionTimer, EaseSelect easing) {
	return QuaternionMath::Slerp(start, target, GetProgress(motionTime, motionTimer, easing));
}

Quaternion BossMotion::RotateZ(const Quaternion& baseRotation, float startAngle, float targetAngle, float motionTime, float motionTimer, EaseSelect easing) {
	const float angle = Lerp(startAngle, targetAngle, motionTime, motionTimer, easing);
	return baseRotation * QuaternionMath::RotateZ(angle * std::numbers::pi_v<float>);
}

void BossMotion::Shake(Camera* camera, float time, const Vector3& amplitude, float frequency) {
	if (camera) {
		camera->StartShake(time, amplitude, frequency);
	}
}

Vector3 BossMotion::GetFarthestBoxPoint(std::span<const Transform> boxes, const Vector3& scale) {
	Vector3 tip;
	float longest = 0.0f;
	for (const auto& box : boxes) {
		const Vector3 center = box.translate * scale;
		const float radius = Box::GetScaledRadius(box.scale * scale);
		const Vector3 end = center + Vector3Math::NormalizeWithFallback(center, {1.0f, 0.0f, 0.0f}) * radius;
		const float length = Vector3Math::LengthSq(end);
		if (length > longest) {
			tip = end;
			longest = length;
		}
	}

	return tip;
}

void BossMotion::Chase(Vector3& position, float& currentSpeed, const Vector3& target, float speed, float acceleration, float arrivalRange, float deltaTime) {
	const float distance = Vector3Math::Distance(position, target);
	if (distance <= arrivalRange) {
		position = target;
		currentSpeed = 0.0f;
		return;
	}

	currentSpeed = (std::min)(currentSpeed + acceleration * deltaTime, speed);
	const float progress = (std::min)(currentSpeed * deltaTime / distance, 1.0f);
	position = Vector3Math::Lerp(position, target, progress);
	if (Vector3Math::Distance(position, target) > arrivalRange) {
		return;
	}

	position = target;
	currentSpeed = 0.0f;
}

bool BossMotion::Homing(Vector3& position, Quaternion& heading, const Vector3& target, float speed, float turnSpeed, float arrivalRange, float deltaTime) {
	const Vector3 toTarget = target - position;
	const float distance = Vector3Math::Length(toTarget);
	if (distance <= (std::max)(arrivalRange, 0.0f)) {
		position = target;
		return true;
	}

	if (deltaTime <= 0.0f || speed <= 0.0f || turnSpeed <= 0.0f) { return false; }

	const Quaternion targetHeading = QuaternionMath::LookRotation(toTarget, { 0.0f, 1.0f, 0.0f });
	heading = QuaternionMath::RotateTowards(heading, targetHeading, turnSpeed * deltaTime);


	const float moveSpeed = (std::min)(speed, distance * turnSpeed * 0.5f);
	const float moveDistance = (std::min)(moveSpeed * deltaTime, distance);
	position += QuaternionMath::RotateVector(heading, { 0.0f, 0.0f, 1.0f }) * moveDistance;
	if (Vector3Math::Distance(position, target) > (std::max)(arrivalRange, 0.0f)) { 
		return false; 
	}

	position = target;
	return true;
}
