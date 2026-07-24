#include "FollowCamera.h"
#include <algorithm>
#include <cmath>
#include "../LookOn/LockOn.h"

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
	enemySoftZoneSprite_.material_.psoType = PSOType::Transparent;
	enemySoftZoneSprite_.material_.color = { 1.0f,1.0f,0.0f,0.10f };
	enemyHardZoneSprite_.texture_ = GetWhiteTexture1x1();
	enemyHardZoneSprite_.material_.psoType = PSOType::Transparent;
	enemyHardZoneSprite_.material_.color = { 1.0f,1.0f,0.0f,0.05f };
	orbitYaw_ = 0.0f;
	orbitPitch_ = 0.0f;

}



//=======================更新処理========================
void FollowCamera::Update() {
	ImGuiSetting();
	if (lockOn_ && lockOn_->ExistTarget()) {
		UpdateLocked();
	} else {
		compositionPitchOffset_ = 0.0f;
		UpdateFree();
	}
}


//=======================後更新処理========================
void FollowCamera::PostUpdate() {
	//world計算の値を取るのでPostで処理
	if (target_) {

		// Orbit位置を決める回転を作る。
		Quaternion orbitYaw = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), orbitYaw_);
		Quaternion orbitPitch = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), orbitPitch_);

		Quaternion orbitRotation = orbitYaw * orbitPitch;

		// Orbit中心の周りで、目標カメラ位置を決める。
		Vector3 rotatedOffset = QuaternionMath::RotateVector(orbitRotation, orbitOffset_);
		desiredCameraTransform_.translate = orbitCenter_ + rotatedOffset;

		// ロック中は、Playerを画面下のアンカー位置へ置く。
		if (lockOn_ && lockOn_->ExistTarget()) {
			desiredCameraTransform_.rotation = CalculatePlayerAnchoredRotation(desiredCameraTransform_.translate, orbitCenter_);
		} else {
			// 非ロック中は、従来どおりOrbit回転がそのままカメラの向きになる。
			desiredCameraTransform_.rotation = orbitRotation;
		}

		// 実際のカメラを、各状態から求めた目標Transformへ滑らかに追従させる。
		transform_.translate = Vector3Math::SmoothDamp(transform_.translate, desiredCameraTransform_.translate, cameraPositionVelocity_, cameraPositionSmoothTime_, GetDeltaTime());

		float rotationT = 1.0f - std::exp(-cameraRotationFollowSpeed_ * GetDeltaTime());
		transform_.rotation = QuaternionMath::Slerp(transform_.rotation, desiredCameraTransform_.rotation, rotationT);
	}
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
	};

	ImGui::DragFloat("Player Screen Anchor Y", &playerScreenAnchorY_, 0.001f, 0.0f, 1.0f);
	ImGuiScreenZone("Enemy Soft", enemySoftZone_);
	ImGuiScreenZone("Enemy Hard", enemyHardZone_);
	//はみ出てる量を書き出しておく
	ImGui::SeparatorText("Lock Composition Debug");

	ImGui::Text("Enemy Screen: (%.3f, %.3f)", enemyScreenPos_.x, enemyScreenPos_.y);
	ImGui::Text("Enemy Overflow   Soft:(%.3f, %.3f) Hard:(%.3f, %.3f)", enemySoftOverflow_.x, enemySoftOverflow_.y, enemyHardOverflow_.x, enemyHardOverflow_.y);

	ImGui::End();
#endif // USE_IMGUI
}


void FollowCamera::RegisterGlobalVariables() {
	GetGlobalVariables()->CreatGroup(className);
	GetGlobalVariables()->AddItem(className, " groupSoftSpeed", groupSoftSpeed_);

}

void FollowCamera::ApplyGlobalVariables() {
	groupSoftSpeed_ = GetGlobalVariables()->GetValue<float>(className, " groupSoftSpeed");
}

//=============================================================================
// ロックオン中の構図制御
//=============================================================================

//=======================敵のロックオン中の処理========================
void FollowCamera::UpdateLocked() {
	float dt = GetDeltaTime();

	orbitCenter_ = Vector3Math::SmoothDamp(orbitCenter_, GetTargetTransform().translate, orbitCenterVelocity_, orbitCenterSmoothTime_, GetDeltaTime());

	Vector3 enemyWorldPos = lockOn_->GetTargetPosition();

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

	float enemyPitchCorrection = 0.0f;
	if (enemyHardOverflow_.y != 0.0f) {
		// Hard Zoneの外では、Zone境界へ戻す角度をそのまま適用する。
		// 最終カメラTransform側の補間によって、見た目の回転だけは滑らかにする。
		enemyPitchCorrection = NormalizedOverflowToAngle(enemyHardOverflow_).y;
	} else {
		// Soft Zoneの外では、時間をかけて中央側へ戻す。
		enemyPitchCorrection = NormalizedOverflowToAngle(enemySoftOverflow_).y * groupSoftSpeed_ * dt;
	}

	// Playerは視線側で画面下のアンカー位置を保つ。
	// PitchはEnemyを上側のZoneへ収めるためだけに使う。
	compositionPitchOffset_ += enemyPitchCorrection;
	compositionPitchOffset_ = std::clamp(compositionPitchOffset_, -1.5f, 0.5f);

	orbitPitch_ = std::clamp(distancePitch + compositionPitchOffset_, -1.5f, 1.5f);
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
	orbitCenter_ = GetTargetTransform().translate;

	if (IsPadConnected()) {
		Vector2 stick = GetRightStick();

		orbitYaw_ += stick.x * kRotateSpeed * GetDeltaTime();
		//リバースカメラ派なのでspeed反転
		orbitPitch_ += stick.y * -kRotateSpeed * GetDeltaTime();
		orbitPitch_ = std::clamp(orbitPitch_, -1.5f, 1.5f);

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
