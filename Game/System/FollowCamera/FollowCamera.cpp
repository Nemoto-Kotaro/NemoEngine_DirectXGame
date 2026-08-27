#include "FollowCamera.h"
#include <algorithm>
#include <cmath>
#include "../LookOn/LockOn.h"
#include "Game/Collision/Collider.h"

using namespace NemoEngine;

//====================================================
//初期化:更新
//====================================================

//=======================初期化処理========================
void FollowCamera::Initialize(float windowWidth, float windowHeight) {
	Camera::Initialize(windowWidth, windowHeight);
	SetFarZ(500.0f);

	transform_.translate = { 0.0f,10.0f,0.0f };
	desiredCameraTransform_ = transform_;
	enemySoftZoneSprite_.texture_ = GetWhiteTexture1x1();
	enemySoftZoneSprite_.material_.psoName = "Transparent";
	enemySoftZoneSprite_.material_.color = { 1.0f,1.0f,0.0f,0.10f };
	enemyHardZoneSprite_.texture_ = GetWhiteTexture1x1();
	enemyHardZoneSprite_.material_.psoName = "Transparent";
	enemyHardZoneSprite_.material_.color = { 1.0f,1.0f,0.0f,0.05f };
	orbitYaw_ = 0.0f;
	orbitPitch_ = 0.0f;
	fixedDirection_ = transform_.rotation;

}



//=======================更新処理========================
void FollowCamera::Update() {
	ImGuiSetting();
	if (isHitStopping_) {
		return;
	}

	UpdateCameraState();
}

void FollowCamera::UpdateCameraState() {
	if (lockOn_ && lockOn_->ExistTarget()) {
		UpdateLocked();
	} else {
		compositionPitchOffset_ = 0.0f;
		UpdateFree();
	}

}


//=======================後更新処理========================
void FollowCamera::PostUpdate() {
	if (isHitStopping_) {
		return;
	}

	//world計算の値を取るのでPostで処理
	if (target_) {
		UpdateDesiredCameraTransform();

		// 実際のカメラを、各状態から求めた目標Transformへ滑らかに追従させる。
		transform_.translate = Vector3Math::SmoothDamp(transform_.translate, desiredCameraTransform_.translate, cameraPositionVelocity_, cameraPositionSmoothTime_, GetDeltaTime());

		float rotationT = 1.0f - std::exp(-cameraRotationFollowSpeed_ * GetDeltaTime());
		transform_.rotation = QuaternionMath::Slerp(transform_.rotation, desiredCameraTransform_.rotation, rotationT);
	}

}

Transform FollowCamera::CalculateIdealTransform() const {
	const Quaternion orbitYaw = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), orbitYaw_);
	const Quaternion orbitPitch = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), orbitPitch_);
	const Quaternion orbitRotation = orbitYaw * orbitPitch;

	Vector3 cameraOffset = orbitOffset_;
	if (lockOn_ && lockOn_->ExistTarget()) {
		cameraOffset.z -= lockOnDistanceOffset_;
	}

	Transform idealTransform = Transform::Identity();
	idealTransform.translate = orbitCenter_ + QuaternionMath::RotateVector(orbitRotation, cameraOffset);
	idealTransform.rotation = lockOn_ && lockOn_->ExistTarget()
		? CalculatePlayerAnchoredRotation(idealTransform.translate, orbitCenter_)
		: orbitRotation;
	return idealTransform;
}

void FollowCamera::UpdateDesiredCameraTransform() {
	desiredCameraTransform_ = CalculateIdealTransform();

	const bool isCameraBlocked = ResolveCameraCollision();
	if (isCameraBlocked) {
		if (lockOn_ && lockOn_->ExistTarget()) {
			desiredCameraTransform_.rotation = CalculatePlayerAnchoredRotation(desiredCameraTransform_.translate, orbitCenter_);
		} else {
			desiredCameraTransform_.rotation = QuaternionMath::LookRotation(GetTargetTransform().translate - desiredCameraTransform_.translate, { 0.0f, 1.0f, 0.0f });
		}

	}

	if (isDirectionFixed_) {
		desiredCameraTransform_.rotation = fixedDirection_;
	}

}

void FollowCamera::SetDirectionFixed(bool isFixed) {
	if (isFixed && !isDirectionFixed_) {
		fixedDirection_ = transform_.rotation;
	}

	isDirectionFixed_ = isFixed;
}

void FollowCamera::SetFixedDirection(const Quaternion& direction) {
	fixedDirection_ = direction;
	isDirectionFixed_ = true;
}

void FollowCamera::SnapToIdealTransform() {
	if (!target_) {
		return;
	}

	// 通常更新と同じ状態更新を一度通してから、補間なしで理想Transformへ置く。
	UpdateCameraState();
	UpdateDesiredCameraTransform();
	transform_ = desiredCameraTransform_;
	cameraPositionVelocity_ = {};
}

bool FollowCamera::CanPlaceCameraAtOrbitPitch(float orbitPitch) const {
	if (!isCollisionEnabled_) {
		return true;
	}

	const Quaternion orbitYaw = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), orbitYaw_);
	const Quaternion pitch = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), orbitPitch);
	const Vector3 candidatePosition = orbitCenter_ + QuaternionMath::RotateVector(orbitYaw * pitch, orbitOffset_);
	return candidatePosition.y >= kGroundHeight + kCollisionRadius;
}

bool FollowCamera::ResolveCameraCollision() {
	if (!isCollisionEnabled_) {
		return false;
	}

	bool isPositionAdjusted = false;
	if (desiredCameraTransform_.translate.y < kGroundHeight + kCollisionRadius) {
		desiredCameraTransform_.translate.y = kGroundHeight + kCollisionRadius;
		isPositionAdjusted = true;
	}

	const Vector3 startPosition = GetTargetTransform().translate;
	const Vector3 endPosition = desiredCameraTransform_.translate;
	const Vector3 segment = endPosition - startPosition;
	const float segmentLength = Vector3Math::Length(segment);
	float nearestHitT = 1.0f;

	for (const Collider* collider : collisionObstacles_) {
		if (!collider || !collider->IsEnabled() || collider->GetShapeType() != CollisionShapeType::Cylinder) {
			continue;
		}

		const Cylinder obstacle = collider->GetWorldCylinder();
		const float expandedRadius = obstacle.radius + kCollisionRadius;
		const float expandedTop = obstacle.center.y + obstacle.halfHeight + kCollisionRadius;
		const float expandedBottom = obstacle.center.y - obstacle.halfHeight - kCollisionRadius;
		const float startX = startPosition.x - obstacle.center.x;
		const float startZ = startPosition.z - obstacle.center.z;
		const bool isStartInsideExpandedObstacle = startX * startX + startZ * startZ <= expandedRadius * expandedRadius && startPosition.y >= expandedBottom && startPosition.y <= expandedTop;

		// プレイヤーがボスに密着している時は、カメラ半径で膨らませたColliderの内側から
		// 線分が始まる。ここで出口を衝突扱いすると、カメラだけが不自然に拘束される。
		if (isStartInsideExpandedObstacle) {
			continue;
		}

		auto TryRegisterHit = [&](float t, bool isSideHit) {
			if (t < 0.0f || t > nearestHitT) {
				return;
			}

			const Vector3 hitPosition = startPosition + segment * t;
			const float horizontalX = hitPosition.x - obstacle.center.x;
			const float horizontalZ = hitPosition.z - obstacle.center.z;
			const float horizontalDistanceSq = horizontalX * horizontalX + horizontalZ * horizontalZ;
			if (isSideHit) {
				if (hitPosition.y < expandedBottom || hitPosition.y > expandedTop) {
					return;
				}

			} else if (horizontalDistanceSq > expandedRadius * expandedRadius) {
				return;
			}

			nearestHitT = t;
		};

		const float a = segment.x * segment.x + segment.z * segment.z;
		const float b = 2.0f * (startX * segment.x + startZ * segment.z);
		const float c = startX * startX + startZ * startZ - expandedRadius * expandedRadius;
		const float discriminant = b * b - 4.0f * a * c;
		if (a > 0.000001f && discriminant >= 0.0f) {
			const float sqrtDiscriminant = std::sqrt(discriminant);
			TryRegisterHit((-b - sqrtDiscriminant) / (2.0f * a), true);
			TryRegisterHit((-b + sqrtDiscriminant) / (2.0f * a), true);
		}

		if (std::abs(segment.y) > 0.000001f) {
			TryRegisterHit((expandedTop - startPosition.y) / segment.y, false);
			TryRegisterHit((expandedBottom - startPosition.y) / segment.y, false);
		}

	}

	if (nearestHitT < 1.0f && segmentLength > 0.0001f) {
		const float paddingT = kCollisionPadding / segmentLength;
		desiredCameraTransform_.translate = startPosition + segment * (std::max)(0.0f, nearestHitT - paddingT);
		isPositionAdjusted = true;
	}

	if (isPositionAdjusted) {
		cameraPositionVelocity_ = {};
	}

	return isPositionAdjusted;
}


//=============================================================================
// ImGui による調整
//=============================================================================

//=======================ImGuiでの調整========================
void FollowCamera::ImGuiSetting() {
#ifdef USE_IMGUI
	ImGui::Begin("FCameraSetting");
	ImGui::Checkbox("isZoneDisplay", &isZoneDisplay);

	ImGui::DragFloat3("FCameraTrans", &transform_.translate.x, 0.1f);
	if (ImGui::DragFloat3("FCameraRot", &rotationEdit_.x, 0.05f)) {
		transform_.rotation = QuaternionMath::FromEuler(rotationEdit_);
	}

	ImGui::DragFloat("Player Screen Anchor Y", &playerScreenAnchorY_, 0.001f);
	ImGui::DragFloat("Target Radius Distance Rate", &kTargetRadiusDistanceRate_, 0.1f);
	ImGui::SeparatorText("Free Camera Auto Follow");
	ImGui::DragFloat("Side Follow Speed", &freeCameraSideFollowSpeed_, 0.1f);
	ImGui::DragFloat("Manual Input Delay", &manualCameraInputDelay_, 0.01f);
	ImGui::DragFloat("Mouse Rotate Sensitivity", &mouseRotateSensitivity_, 0.0001f);
	if (ImGui::CollapsingHeader("Camera Collision")) {
		ImGui::Checkbox("Enable", &isCollisionEnabled_);
		ImGui::DragFloat("Collision Radius", &kCollisionRadius, 0.01f);
		ImGui::DragFloat("Collision Padding", &kCollisionPadding, 0.01f);
	}

	ImGuiScreenZone("Enemy Soft", enemySoftZone_);
	ImGuiScreenZone("Enemy Hard", enemyHardZone_);
	//はみ出てる量を書き出しておく
	ImGui::SeparatorText("Lock Composition Debug");

	ImGui::Text("Enemy Screen: (%.3f, %.3f)", enemyScreenPos_.x, enemyScreenPos_.y);
	ImGui::Text("Enemy Overflow   Soft:(%.3f, %.3f) Hard:(%.3f, %.3f)", enemySoftOverflow_.x, enemySoftOverflow_.y, enemyHardOverflow_.x, enemyHardOverflow_.y);

	if(ImGui::Button("Shake")) {
		StartShake(0.25f, { 0.15f, 0.10f, 0.0f }, 25.0f);
	}

	ImGui::End();
#endif // USE_IMGUI
}

//=============================================================================
// ロックオン中の構図制御
//=============================================================================

//=======================敵のロックオン中の処理========================
void FollowCamera::UpdateLocked() {
	float dt = GetDeltaTime();

	orbitCenter_ = Vector3Math::SmoothDamp(orbitCenter_, GetTargetTransform().translate, orbitCenterVelocity_, orbitCenterSmoothTime_, GetDeltaTime());

	Vector3 enemyWorldPos = lockOn_->GetTargetPosition();
	// 対象の高さと設定球の半径から、ロックオン中の理想Orbit距離を直接決める。
	const float targetDistanceOffset = (std::max)(enemyWorldPos.y * kTargetHeightDistanceRate_, 0.0f) +
		lockOn_->GetTargetRadius() * kTargetRadiusDistanceRate_;
	const float distanceT = 1.0f - std::exp(-kTargetHeightDistanceFollowSpeed_ * dt);
	lockOnDistanceOffset_ = std::lerp(lockOnDistanceOffset_, targetDistanceOffset, distanceT);

	Vector3 horizontalToEnemy = enemyWorldPos - orbitCenter_;
	horizontalToEnemy.y = 0.0f;

	float distancePitch = CalculateTargetOrbitPitch(NemoEngine::Vector3Math::Length(horizontalToEnemy));

	// 各対象の画面上の位置を、0.0～1.0 の座標で取得する
	enemyScreenPos_ = WorldToNormalizedScreen(enemyWorldPos);

	//はみ出し量をチェック
	enemySoftOverflow_ = enemySoftZone_.Overflow(enemyScreenPos_);
	enemyHardOverflow_ = enemyHardZone_.Overflow(enemyScreenPos_);

	float targetOrbitYaw = CalculateTargetOrbitYaw(orbitCenter_, enemyWorldPos);
	float yawDifference = std::atan2(std::sin(targetOrbitYaw - orbitYaw_), std::cos(targetOrbitYaw - orbitYaw_));
	float yawT = 1.0f - std::exp(-orbitYawFollowSpeed_ * dt);
	orbitYaw_ += yawDifference * yawT;

	compositionPitchOffset_ = 0.0f;
	orbitPitch_ = std::clamp(distancePitch, -1.5f, 1.5f);
}

//=======================はみ出し量→ラジアン========================
Vector2 FollowCamera::NormalizedOverflowToAngle(const Vector2& overflow) const {
	// 縦FOVから、画面横方向のFOVも求める
	float verticalFov = GetFovY();

	Vector2 screenSize = Get2DTargetScreenSize();
	float aspect = screenSize.x / screenSize.y;

	float horizontalFov = 2.0f * std::atan(std::tan(verticalFov * 0.5f) * aspect);

	// overflow は画面幅・高さに対する割合。
	// 1.0 で画面全体ぶんのずれに相当する。
	return { overflow.x * horizontalFov,overflow.y * verticalFov };
}


///========================位置からOrbitYawを求める========================
float FollowCamera::CalculateTargetOrbitYaw(const Vector3& playerPosition, const Vector3& enemyPosition) const {
	Vector3 toEnemy = enemyPosition - playerPosition;
	toEnemy.y = 0.0f;

	if (Vector3Math::LengthSq(toEnemy) <= 0.0001f) {
		return orbitYaw_;
	}

	return std::atan2(toEnemy.x, toEnemy.z);
}

///========================水平距離からOrbitPitchを求める========================
float FollowCamera::CalculateTargetOrbitPitch(float enemyDistance) const {
	float distanceRange = pitchFarDistance_ - pitchNearDistance_;

	if (distanceRange <= 0.0f) {
		return pitchNear_;
	}

	float t = std::clamp((enemyDistance - pitchNearDistance_) / distanceRange, 0.0f, 1.0f);
	t = t * t * (3.0f - 2.0f * t);

	return pitchNear_ + (pitchFar_ - pitchNear_) * t;
}

///========================Playerを画面上のアンカー位置へ置く回転を求める========================
Quaternion FollowCamera::CalculatePlayerAnchoredRotation(const Vector3& cameraPosition, const Vector3& playerPosition) const {
	Vector3 toPlayer = playerPosition - cameraPosition;

	if (Vector3Math::LengthSq(toPlayer) <= 0.0001f) {
		return transform_.rotation;
	}

	Vector3 worldUp = Vector3(0.0f, 1.0f, 0.0f);
	float targetNdcY = 1.0f - playerScreenAnchorY_ * 2.0f;
	float targetPlayerAngle = std::atan(targetNdcY * std::tan(GetFovY() * 0.5f));

	Quaternion baseRotation = QuaternionMath::LookRotation(toPlayer, worldUp);
	Quaternion localPitch = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), targetPlayerAngle);
	return baseRotation * localPitch;
}

//=============================================================================
// 非ロック時のカメラ操作
//=============================================================================


//=======================自由にカメラを動かす========================
void FollowCamera::UpdateFree() {
	lockOnDistanceOffset_ = 0.0f;
	orbitCenter_ = GetTargetTransform().translate;
	// 討伐演出中は、カメラ入力・自動回転のどちらも受け付けない。
	if (isDirectionFixed_) {
		return;
	}

	const float deltaTime = GetDeltaTime();
	manualCameraInputTimer_ = (std::max)(0.0f, manualCameraInputTimer_ - deltaTime);
	bool isManualCameraInput = false;

	if (IsPadConnected()) {
		Vector2 stick = GetRightStick();
		isManualCameraInput = stick.x * stick.x + stick.y * stick.y > 0.01f;
		ApplyOrbitRotation({ stick.x * kRotateSpeed * deltaTime, stick.y * -kRotateSpeed * deltaTime });
	}

	bool isMouseCapturedByImGui = false;
#ifdef USE_IMGUI
	// 全画面DockSpaceではWantCaptureMouseがゲーム画面上でもtrueになるため、
	// 実際のImGui項目を操作している時だけカメラ入力を止める。
	isMouseCapturedByImGui = ImGui::IsAnyItemHovered() || ImGui::IsAnyItemActive();
#endif
	if (!isMouseCapturedByImGui) {
		const Vector2 mouseMove = GetMouseMovement();
		const Vector2 mouseInput = { -mouseMove.x * mouseRotateSensitivity_, -mouseMove.y * mouseRotateSensitivity_ };
		isManualCameraInput = isManualCameraInput || mouseInput.x * mouseInput.x + mouseInput.y * mouseInput.y > 0.000001f;
		ApplyOrbitRotation(mouseInput);
	}

	if (isManualCameraInput) {
		manualCameraInputTimer_ = manualCameraInputDelay_;
		return;
	}

	if (!isTargetMoving_ || manualCameraInputTimer_ > 0.0f) {
		return;
	}

	//横移動の割合を見てその方向にカメラを向ける
	Vector3 cameraRight = QuaternionMath::RotateVector(transform_.rotation, { 1.0f, 0.0f, 0.0f });
	cameraRight.y = 0.0f;
	cameraRight = Vector3Math::Normalize(cameraRight);
	const float sideMoveAmount = Vector3Math::Dot(moveDirection_, cameraRight);
	if (std::abs(sideMoveAmount) <= 0.01f) {
		return;
	}

	orbitYaw_ += sideMoveAmount * freeCameraSideFollowSpeed_ * deltaTime;
}

//=======================回転入力の反映========================
void FollowCamera::ApplyOrbitRotation(const Vector2& rotationInput) {
	orbitYaw_ += rotationInput.x;

	// リバースカメラ。地面へ潜るピッチ入力は受け付けない。
	const float candidatePitch = std::clamp(orbitPitch_ + rotationInput.y, -1.5f, 1.5f);
	if (CanPlaceCameraAtOrbitPitch(candidatePitch)) {
		orbitPitch_ = candidatePitch;
	}

}

//=======================追従対象の位置の取得========================
Transform FollowCamera::GetTargetTransform() const {
	if (target_) {
		return *target_;
	}

	return Transform::Identity();
}


//=============================================================================
// デバッグ表示
//=============================================================================
#ifdef _DEBUG

//=======================カメラ補正Zoneの描画========================
void FollowCamera::DrawDebugZone() {
	if (isZoneDisplay) {
		auto MakeZoneTransform = [this](const ScreenZone& zone) {
			Vector2 screenSize = Get2DTargetScreenSize();
			return Transform2D{
				.scale{ zone.size * screenSize },
				.rotation{ 0.0f },
				.position{ zone.center * screenSize }
			};
		};

		DrawSprite(enemyHardZoneSprite_, MakeZoneTransform(enemyHardZone_));
		DrawSprite(enemySoftZoneSprite_, MakeZoneTransform(enemySoftZone_));
	}

}

#endif



//=============================================================================
// ScreenZoneの関数実装
//=============================================================================
Vector2 ScreenZone::Overflow(const Vector2& point) const {
	Vector2 overflow{};

	if (point.x < Left()) {
		overflow.x = point.x - Left();
	} else if (point.x > Right()) {
		overflow.x = point.x - Right();
	}

	if (point.y < Top()) {
		overflow.y = point.y - Top();
	} else if (point.y > Bottom()) {
		overflow.y = point.y - Bottom();
	}

	return overflow;
}

Vector2 FollowCamera::WorldToNormalizedScreen(
	const Vector3& worldPosition) const {

	Vector2 screenPosition = WorldToScreen(worldPosition);
	Vector2 screenSize = Get2DTargetScreenSize();

	return {
		screenPosition.x / screenSize.x,
		screenPosition.y / screenSize.y
	};
}
