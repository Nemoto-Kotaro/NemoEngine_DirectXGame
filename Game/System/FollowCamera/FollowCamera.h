#pragma once
#include "Engine/NemoEngine.h"
#include <vector>
class LockOn;
class Collider;

//========画面上の範囲の構造体(他クラスで必要になったら分ける)========
struct ScreenZone {
	NemoEngine::Vector2 center;
	NemoEngine::Vector2 size;

	float Left() const { return center.x - size.x * 0.5f; }
	float Right() const { return center.x + size.x * 0.5f; }
	float Top() const { return center.y - size.y * 0.5f; }
	float Bottom() const { return center.y + size.y * 0.5f; }
	NemoEngine::Vector2 Overflow(const NemoEngine::Vector2& point) const;
};


//追従カメラ
class FollowCamera :public NemoEngine::Camera {
public:
	//========公開部分========
	void Initialize(float windowWidth, float windowHeight) override;
	void Update() override;
	void PostUpdate() override;

#ifdef _DEBUG
	void DrawDebugZone();
#endif

private:
	//========非公開部分========
	NemoEngine::Transform GetTargetTransform() const;
	void ImGuiSetting();
	void UpdateCameraState();
	void UpdateLocked();
	void UpdateFree();
	NemoEngine::Transform CalculateIdealTransform() const;
	void UpdateDesiredCameraTransform();
	void ApplyOrbitRotation(const NemoEngine::Vector2& rotationInput);
	bool ResolveCameraCollision();
	bool CanPlaceCameraAtOrbitPitch(float orbitPitch) const;

	float CalculateTargetOrbitYaw(const NemoEngine::Vector3& playerPosition, const NemoEngine::Vector3& enemyPosition) const;
	float CalculateTargetOrbitPitch(float enemyDistance) const;
	NemoEngine::Quaternion CalculatePlayerAnchoredRotation(const NemoEngine::Vector3& cameraPosition, const NemoEngine::Vector3& playerPosition) const;

	NemoEngine::Vector2 NormalizedOverflowToAngle(const NemoEngine::Vector2& overflow) const;
	NemoEngine::Vector2 WorldToNormalizedScreen(const NemoEngine::Vector3& worldPosition) const;
private:
	const NemoEngine::Transform* target_ = nullptr;
	static inline float kRotateSpeed = 1.0f;
	static inline float mouseRotateSensitivity_ = 0.0025f;

	//最終的に目指すカメラのTransform
	NemoEngine::Transform desiredCameraTransform_;
	NemoEngine::Vector3 cameraPositionVelocity_;
	static inline float cameraPositionSmoothTime_ = 0.05f;
	static inline float cameraRotationFollowSpeed_ = 20.0f;

	//Orbitのoffset
	NemoEngine::Vector3 orbitCenter_;
	NemoEngine::Vector3 orbitCenterVelocity_;
	static inline float orbitCenterSmoothTime_ = 0.15f;

	static inline NemoEngine::Vector3 orbitOffset_ = {0.0f, 1.0f, -6.0f};

	float orbitYaw_;
	float orbitPitch_;
	static inline float orbitYawFollowSpeed_ = 8.0f;

	//=============非ロック時の自動追従=============

	NemoEngine::Vector3 moveDirection_ = { 0.0f, 0.0f, 1.0f };
	bool isTargetMoving_ = false;
	float manualCameraInputTimer_ = 0.0f;
	static inline float freeCameraSideFollowSpeed_ = 0.8f;
	static inline float manualCameraInputDelay_ = 0.5f;

	static inline float pitchNearDistance_ = 3.0f;
	static inline float pitchFarDistance_ = 20.0f;
	static inline float pitchNear_ = 0.45f;
	static inline float pitchFar_ = 0.15f;

	float compositionPitchOffset_ = 0.0f;
	float lockOnDistanceOffset_ = 0.0f;
	static inline float kTargetHeightDistanceRate_ = 1.2f;
	static inline float kTargetRadiusDistanceRate_ = 2.0f;
	static inline float kTargetHeightDistanceFollowSpeed_ = 8.0f;

	const LockOn* lockOn_ = nullptr;
private:

	//========ロックオンカメラのゾーンの変数========

	bool isZoneDisplay = true;
	// Playerをロックオン中に置く、0.0～1.0の正規化画面Y座標。
	float playerScreenAnchorY_ = 0.70f;

	// Enemyを収めたい、0.0～1.0の正規化画面座標の範囲。
	ScreenZone enemySoftZone_ = { { 0.5f, 0.35f }, { 0.40f, 0.20f } };
	ScreenZone enemyHardZone_ = { { 0.5f, 0.35f }, { 0.70f, 0.36f } };

	//各ゾーンの描画用
	NemoEngine::Sprite enemySoftZoneSprite_;
	NemoEngine::Sprite enemyHardZoneSprite_;

	//Enemyの正規化スクリーン座標(デバック用)
	NemoEngine::Vector2 enemyScreenPos_;

	//Enemyの各ゾーンからのはみ出し量(デバック用)
	NemoEngine::Vector2 enemySoftOverflow_;
	NemoEngine::Vector2 enemyHardOverflow_;

public:
	const NemoEngine::Transform& GetTransform() const { return transform_; };
	void SetTarget(const NemoEngine::Transform* target) { target_ = target; };
	void SetMoveDirection(const NemoEngine::Vector3& direction, bool isMoving) { moveDirection_ = direction; isTargetMoving_ = isMoving; }
	void SetLockOn(const LockOn* lockOn) { lockOn_ = lockOn; };
	void SetDirectionFixed(bool isFixed);
	void SetFixedDirection(const NemoEngine::Quaternion& direction);
	void SnapToIdealTransform();
	void SetHitStop(bool isHitStopping) { isHitStopping_ = isHitStopping; }
	void SetCollisionObstacles(const std::vector<const Collider*>& colliders) { collisionObstacles_ = colliders; }
	void SetCollisionTargetCollider(const Collider* collider) { collisionTargetCollider_ = collider; }

private:
	bool isHitStopping_ = false;
	bool isDirectionFixed_ = false;
	NemoEngine::Quaternion fixedDirection_{};

	//=============カメラのめり込み防止=============

	std::vector<const Collider*> collisionObstacles_;
	const Collider* collisionTargetCollider_ = nullptr;
	static inline bool isCollisionEnabled_ = true;
	static inline float kCollisionRadius = 0.35f;
	static inline float kCollisionPadding = 0.05f;
	static inline float kGroundHeight = 0.0f;
};

#ifdef USE_IMGUI
inline void ImGuiScreenZone(const char* label, ScreenZone& zone) {
	ImGui::PushID(label);

	ImGui::SeparatorText(label);
	ImGui::DragFloat2("Center", &zone.center.x, 0.001f, 0.0f, 1.0f);
	ImGui::DragFloat2("Size", &zone.size.x, 0.001f, 0.0f, 1.0f);

	ImGui::PopID();
}

#endif // USE_IMGUI
