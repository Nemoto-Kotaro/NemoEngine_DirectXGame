#include "FollowCamera.h"
#include <algorithm>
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
	softZoneSprite_.texture_ = GetWhiteTexture1x1();
	softZoneSprite_.material_.psoType = PSOType::Transparent;
	softZoneSprite_.material_.color = { 1.0f,0.0f,0.0f,0.1f };
	hardZoneSprite_.texture_ = GetWhiteTexture1x1();
	hardZoneSprite_.material_.psoType = PSOType::Transparent;
	hardZoneSprite_.material_.color = { 0.0f,0.0f,1.0f,0.1f };

	playerSoftZoneSprite_.texture_ = GetWhiteTexture1x1();
	playerSoftZoneSprite_.material_.psoType = PSOType::Transparent;
	playerSoftZoneSprite_.material_.color = { 0.0f,1.0f,0.0f,0.10f };
	playerHardZoneSprite_.texture_ = GetWhiteTexture1x1();
	playerHardZoneSprite_.material_.psoType = PSOType::Transparent;
	playerHardZoneSprite_.material_.color = { 0.0f,1.0f,0.0f,0.05f };

	enemySoftZoneSprite_.texture_ = GetWhiteTexture1x1();
	enemySoftZoneSprite_.material_.psoType = PSOType::Transparent;
	enemySoftZoneSprite_.material_.color = { 1.0f,1.0f,0.0f,0.10f };
	enemyHardZoneSprite_.texture_ = GetWhiteTexture1x1();
	enemyHardZoneSprite_.material_.psoType = PSOType::Transparent;
	enemyHardZoneSprite_.material_.color = { 1.0f,1.0f,0.0f,0.05f };
	yaw_ = 0.0f;
	pitch_ = 0.0f;

	reticleSprite_.texture_ = TextureLoad("resources/Textures/Lockon.png");
}



//=======================更新処理========================
void FollowCamera::Update() {
	ImGuiSetting();
	if (lockOn_ && lockOn_->ExistTarget()) {
		UpdateLocked();
	} else {
		UpdateFree();
	}
}


//=======================後更新処理========================
void FollowCamera::PostUpdate() {
	//world計算の値を取るのでPostで処理
	if (target_) {
		Vector3 offset = QuaternionMath::RotateVector(transform_.rotation, offset_);
		transform_.translate = target_->translate + offset;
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

	ImGui::ColorEdit4("softColor", &softZoneSprite_.material_.color.x);
	ImGui::ColorEdit4("hardColor", &hardZoneSprite_.material_.color.x);

	ImGuiScreenZone("Centroid Soft", centroidSoftZone_);
	ImGuiScreenZone("Centroid Hard", centroidHardZone_);
	ImGuiScreenZone("Player Soft", playerSoftZone_);
	ImGuiScreenZone("Player Hard", playerHardZone_);
	ImGuiScreenZone("Enemy Soft", enemySoftZone_);
	ImGuiScreenZone("Enemy Hard", enemyHardZone_);
	ImGui::DragFloat("PlayerWeight", &playerWeight_, 0.05f, 0.0f, 5.0f);
	ImGui::DragFloat("EnemyWeight", &enemyWeight_, 0.05f, 0.0f, 5.0f);


	//はみ出てる量を書き出しておく
	ImGui::SeparatorText("Lock Composition Debug");

	ImGui::Text("Player Screen: (%.3f, %.3f)", playerScreenPos_.x, playerScreenPos_.y);
	ImGui::Text("Player Overflow  Soft:(%.3f, %.3f) Hard:(%.3f, %.3f)", playerSoftOverflow_.x, playerSoftOverflow_.y, playerHardOverflow_.x, playerHardOverflow_.y);

	ImGui::Text("Enemy Screen: (%.3f, %.3f)", enemyScreenPos_.x, enemyScreenPos_.y);
	ImGui::Text("Enemy Overflow   Soft:(%.3f, %.3f) Hard:(%.3f, %.3f)", enemySoftOverflow_.x, enemySoftOverflow_.y, enemyHardOverflow_.x, enemyHardOverflow_.y);

	ImGui::Text("Centroid Screen: (%.3f, %.3f)", centroidScreenPos_.x, centroidScreenPos_.y);
	ImGui::Text("Centroid Overflow Soft:(%.3f, %.3f) Hard:(%.3f, %.3f)", centroidSoftOverflow_.x, centroidSoftOverflow_.y, centroidHardOverflow_.x, centroidHardOverflow_.y);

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

	Vector3 playerWorldPos = GetTargetTransform().translate;
	Vector3 enemyWorldPos = lockOn_->GetTargetPosition();

	// 重心(というか中心点？)を計算
	float totalWeight = playerWeight_ + enemyWeight_;
	float t = enemyWeight_ / totalWeight;
	centroid_ = playerWorldPos + (enemyWorldPos - playerWorldPos) * t;

	// 各対象の画面上の位置を、0.0～1.0 の座標で取得する
	playerScreenPos_ = WorldToNormalizedScreen(playerWorldPos);
	enemyScreenPos_ = WorldToNormalizedScreen(enemyWorldPos);
	centroidScreenPos_ = WorldToNormalizedScreen(centroid_);

	//はみ出し量をチェック
	playerSoftOverflow_ = playerSoftZone_.Overflow(playerScreenPos_);
	playerHardOverflow_ = playerHardZone_.Overflow(playerScreenPos_);

	enemySoftOverflow_ = enemySoftZone_.Overflow(enemyScreenPos_);
	enemyHardOverflow_ = enemyHardZone_.Overflow(enemyScreenPos_);

	centroidSoftOverflow_ = centroidSoftZone_.Overflow(centroidScreenPos_);
	centroidHardOverflow_ = centroidHardZone_.Overflow(centroidScreenPos_);

	// 現段階では中間点だけを既存どおり補正する
	Vector2 deltaAngle = ComputeZoneCorrectionAngle(
		centroidScreenPos_,
		centroidSoftZone_,
		centroidHardZone_,
		groupSoftSpeed_,
		dt
	);

	yaw_ += deltaAngle.x;
	pitch_ += deltaAngle.y;
	pitch_ = std::clamp(pitch_, -1.5f, 1.5f);

	Quaternion yaw = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), yaw_);
	Quaternion pitch = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), pitch_);
	transform_.rotation = yaw * pitch;
}

//=======================ゾーンからのはみ出し量→回転角度========================
Vector2 FollowCamera::ComputeZoneCorrectionAngle(
	const Vector2& screenPosPixel, const ScreenZone& soft, const ScreenZone& hard,
	float softGain, float dt) const {
	Vector2 totalCorrection = { 0.0f, 0.0f };
	// 1. SoftZoneの力を計算 (補間)
	Vector2 softOverflow = soft.Overflow(screenPosPixel);
	totalCorrection += NormalizedOverflowToAngle(softOverflow) * softGain * dt;

	// 2. HardZoneの力を計算 (より強い追従/制限)
	Vector2 hardOverflow = hard.Overflow(screenPosPixel);
	if (hardOverflow.x != 0.0f || hardOverflow.y != 0.0f) {
		// Hardはdtをかけない、または強いGainをかけることで「制限」として機能させる
		totalCorrection += NormalizedOverflowToAngle(hardOverflow);
	}

	return totalCorrection;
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


//=============================================================================
// 非ロック時のカメラ操作
//=============================================================================


//=======================自由にカメラを動かす========================
void FollowCamera::UpdateFree() {
	if (IsPadConnected()) {
		Vector2 stick = GetRightStick();

		yaw_ += stick.x * kRotateSpeed * GetDeltaTime();
		//リバースカメラ派なのでspeed反転
		pitch_ += stick.y * -kRotateSpeed * GetDeltaTime();
		pitch_ = std::clamp(pitch_, -1.5f, 1.5f);

		Quaternion yaw = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), yaw_);
		Quaternion pitch = QuaternionMath::AxisAngle(Vector3(1.0f, 0.0f, 0.0f), pitch_);

		transform_.rotation = yaw * pitch;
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

		DrawSprite(playerHardZoneSprite_, MakeZoneTransform(playerHardZone_));
		DrawSprite(enemyHardZoneSprite_, MakeZoneTransform(enemyHardZone_));
		DrawSprite(playerSoftZoneSprite_, MakeZoneTransform(playerSoftZone_));
		DrawSprite(enemySoftZoneSprite_, MakeZoneTransform(enemySoftZone_));
		DrawSprite(hardZoneSprite_, MakeZoneTransform(centroidHardZone_));
		DrawSprite(softZoneSprite_, MakeZoneTransform(centroidSoftZone_));


		if (lockOn_ && lockOn_->ExistTarget()) {
			Vector2 positionScreen = WorldToScreen(centroid_);
			Transform2D targetTransform_ = { .scale{8.0f,8.0f},.rotation{0.0f},.position{positionScreen} };
			DrawSprite(reticleSprite_, targetTransform_);
		}
	}
}

#endif



//=============================================================================
// ScreenZoneの関数実装
//=============================================================================
bool ScreenZone::Contains(const Vector2& point) const {
	return point.x >= Left() && point.x <= Right() &&
		point.y >= Top() && point.y <= Bottom();
}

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
