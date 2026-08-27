#pragma once
#include "Engine/NemoEngine.h"
#include "Game/Collision/Collider.h"
#include <array>

class BossHands {
public:
	//=============手の状態=============
	static constexpr size_t kHandCount = 2;

	struct Hand {
		NemoEngine::Transform transform;
		NemoEngine::Vector3 homePosition{};
		NemoEngine::Vector3 entranceStartPosition{};
		NemoEngine::Vector3 fallVelocity{};
		Collider attackCollider;
		Collider bodyCollider;
		bool isReturning = false;
		bool isEntering = false;
		bool isFalling = false;
		bool isFallen = false;
	};

	//=============基本処理=============
	void Initialize(
		GameObject* owner,
		NemoEngine::Model* rightHandModel,
		NemoEngine::Model* leftHandModel,
		float radius);

	void Draw(bool isBossActive) const;
	void UpdateColliders(const NemoEngine::Vector3& bossPosition, float radius);
	void UpdateFormation(
		const NemoEngine::Transform& bossTransform,
		const NemoEngine::Transform& headTransform,
		float minimumHeight,
		float headHeightOffset,
		float followSpeed,
		float rotationSpeed,
		float idleYawOffset,
		float radius,
		float deltaTime,
		bool isAttackRunning,
		size_t attackingHandIndex);

	//=============登場と帰還=============
	void StartEntrance(
		const NemoEngine::Transform& bossTransform,
		const NemoEngine::Transform& headTransform,
		float minimumHeight,
		float headHeightOffset,
		float entranceDistance,
		float entranceHeight);
	void CancelEntrance();

	bool UpdateEntrance(
		const NemoEngine::Transform& bossTransform,
		const NemoEngine::Transform& headTransform,
		float minimumHeight,
		float headHeightOffset,
		float entranceTime,
		float rotationSpeed,
		float idleYawOffset,
		float deltaTime);

	void StartReturn();
	void StartReturn(size_t handIndex);
	void UpdateReturn(
		const NemoEngine::Transform& bossTransform,
		const NemoEngine::Transform& headTransform,
		float minimumHeight,
		float headHeightOffset,
		float returnSpeed,
		float rotationSpeed,
		float idleYawOffset,
		float radius,
		float deltaTime);

	//=============落下=============
	void StartFall();
	void UpdateFall(float gravity, float groundHeight, float deltaTime);
	void ResetToHome(
		const NemoEngine::Transform& bossTransform,
		const NemoEngine::Transform& headTransform,
		float minimumHeight,
		float headHeightOffset);

	//=============位置と向き=============
	NemoEngine::Vector3 GetHomePosition(
		size_t handIndex,
		const NemoEngine::Transform& bossTransform,
		const NemoEngine::Transform& headTransform,
		float minimumHeight,
		float headHeightOffset) const;

	NemoEngine::Quaternion GetIdleRotation(size_t handIndex, const NemoEngine::Transform& bossTransform, float yawOffset) const;
	NemoEngine::Quaternion GetFacingRotation(const NemoEngine::Vector3& direction, const NemoEngine::Transform& bossTransform) const;
	void SmoothRotation(NemoEngine::Transform& transform, const NemoEngine::Quaternion& targetRotation, float speed, float deltaTime) const;

	//=============参照取得=============
	Hand& GetHand(size_t index) { return hands_[index]; }
	const Hand& GetHand(size_t index) const { return hands_[index]; }
	std::array<Collider*, kHandCount> GetAttackColliders();
	std::array<Collider*, kHandCount> GetBodyColliders();
	bool IsVisible() const { return isVisible_; }
	bool IsEntranceActive() const { return isEntranceActive_; }
	void SetVisible(bool visible) { isVisible_ = visible; }

private:
	//=============モデルと状態=============
	std::array<Hand, kHandCount> hands_;
	std::array<NemoEngine::Model*, kHandCount> models_{};
	bool isVisible_ = false;
	bool isEntranceActive_ = false;
	float entranceTimer_ = 0.0f;
};
