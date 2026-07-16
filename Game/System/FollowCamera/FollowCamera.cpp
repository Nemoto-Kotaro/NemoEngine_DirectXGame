#include "FollowCamera.h"
#include <algorithm>
#include "../LookOn/LockOn.h"


//====================================================
//初期化:更新:描画
//====================================================

void FollowCamera::Initialize(float windowWidth, float windowHeight) {
	Camera::Initialize(windowWidth, windowHeight);
	SetFarZ(500.0f);

	transform_.translate = { 0.0f,10.0f,0.0f };
	softZoneSprite_.texture_ = NemoEngine::GetWhiteTexture1x1();
	softZoneSprite_.material_.psoType = PSOType::Transparent;
	softZoneSprite_.material_.color = { 1.0f,0.0f,0.0f,0.1f };
	hardZoneSprite_.texture_ = NemoEngine::GetWhiteTexture1x1();
	hardZoneSprite_.material_.psoType = PSOType::Transparent;
	hardZoneSprite_.material_.color = { 0.0f,0.0f,1.0f,0.1f };

	playerSoftZoneSprite_.texture_ = NemoEngine::GetWhiteTexture1x1();
	playerSoftZoneSprite_.material_.psoType = PSOType::Transparent;
	playerSoftZoneSprite_.material_.color = { 0.0f,1.0f,0.0f,0.10f };
	playerHardZoneSprite_.texture_ = NemoEngine::GetWhiteTexture1x1();
	playerHardZoneSprite_.material_.psoType = PSOType::Transparent;
	playerHardZoneSprite_.material_.color = { 0.0f,1.0f,0.0f,0.05f };

	enemySoftZoneSprite_.texture_ = NemoEngine::GetWhiteTexture1x1();
	enemySoftZoneSprite_.material_.psoType = PSOType::Transparent;
	enemySoftZoneSprite_.material_.color = { 1.0f,1.0f,0.0f,0.10f };
	enemyHardZoneSprite_.texture_ = NemoEngine::GetWhiteTexture1x1();
	enemyHardZoneSprite_.material_.psoType = PSOType::Transparent;
	enemyHardZoneSprite_.material_.color = { 1.0f,1.0f,0.0f,0.05f };
	yaw_ = 0.0f;
	pitch_ = 0.0f;

	reticleSprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/Lockon.png");
}


void FollowCamera::Update() {
	ImGuiSetting();
	if (lockOn_ && lockOn_->ExistTarget()) {
		UpdateLocked();
	} else {
		UpdateFree();
	}
}


void FollowCamera::PostUpdate() {
	//world計算の値を取るのでPostで処理
	if (target_) {
		Vector3 offset = QuaternionMath::RotateVector(transform_.rotation, offset_);
		transform_.translate = target_->translate + offset;
	}
}


//====================================================
//内部処理
//====================================================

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

	ImGui::End();
#endif // USE_IMGUI
}


void FollowCamera::RegisterGlobalVariables() {
	NemoEngine::GetGlobalVariables()->CreatGroup(className);
	NemoEngine::GetGlobalVariables()->AddItem(className, " groupSoftSpeed", groupSoftSpeed_);

}

void FollowCamera::ApplyGlobalVariables() {
	groupSoftSpeed_ = NemoEngine::GetGlobalVariables()->GetValue<float>(className, " groupSoftSpeed");
}

//=======================敵のロックオン中の処理========================
void FollowCamera::UpdateLocked() {
	float dt = NemoEngine::GetDeltaTime();

	Vector3 playerWorldPos = GetTargetTransform().translate;
	Vector3 enemyWorldPos = lockOn_->GetTargetPosition();

	// 重心(仮想の注視点)を計算。1:1スタートなので実質は中点
	float totalWeight = playerWeight_ + enemyWeight_;
	float t = enemyWeight_ / totalWeight;
	centroid_ = playerWorldPos + (enemyWorldPos - playerWorldPos) * t;


	Vector3 finalFocusPoint = centroid_;

	//注視点をスクリーン座標に変換してゾーン判定
	Vector2 groupScreenPos = WorldToNormalizedScreen(finalFocusPoint);

	Vector2 deltaAngle = ComputeZoneCorrectionAngle(
		groupScreenPos, centroidSoftZone_, centroidHardZone_,
		groupSoftSpeed_, dt);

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

//=======================ピクセルのはみ出し量→ラジアン========================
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


//=======================フリー状態のカメラ========================
void FollowCamera::UpdateFree() {
	if (NemoEngine::IsPadConnected()) {
		Vector2 stick = NemoEngine::GetRightStick();

		yaw_ += stick.x * kRotateSpeed * NemoEngine::GetDeltaTime();
		//リバースカメラ派なのでspeed反転
		pitch_ += stick.y * -kRotateSpeed * NemoEngine::GetDeltaTime();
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


//=======================LockOn中のカメラ範囲描画========================
#ifdef _DEBUG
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

		NemoEngine::DrawSprite(playerHardZoneSprite_, MakeZoneTransform(playerHardZone_));
		NemoEngine::DrawSprite(enemyHardZoneSprite_, MakeZoneTransform(enemyHardZone_));
		NemoEngine::DrawSprite(playerSoftZoneSprite_, MakeZoneTransform(playerSoftZone_));
		NemoEngine::DrawSprite(enemySoftZoneSprite_, MakeZoneTransform(enemySoftZone_));
		NemoEngine::DrawSprite(hardZoneSprite_, MakeZoneTransform(centroidHardZone_));
		NemoEngine::DrawSprite(softZoneSprite_, MakeZoneTransform(centroidSoftZone_));


		if (lockOn_ && lockOn_->ExistTarget()) {
			Vector2 positionScreen = WorldToScreen(centroid_);
			Transform2D targetTransform_ = { .scale{8.0f,8.0f},.rotation{0.0f},.position{positionScreen} };
			NemoEngine::DrawSprite(reticleSprite_, targetTransform_);
		}
	}
}

#endif



//===================ScreenZoneの関数========================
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
