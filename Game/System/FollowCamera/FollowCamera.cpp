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

	ImGui::DragFloat3("FCameraTrans", &transform_.translate.x, 0.1f);
	if (ImGui::DragFloat3("FCameraRot", &rotationEdit_.x, 0.05f)) {
		transform_.rotation = QuaternionMath::FromEuler(rotationEdit_);
	};

	ImGui::End();
#endif // USE_IMGUI
}

//=======================敵のロックオン中の処理========================
void FollowCamera::UpdateLocked() {
	Vector3 lockOnTargetPos = lockOn_->GetTargetPosition();
	Vector3 dir = Vector3Math::Normalize(lockOnTargetPos - GetTargetTransform().translate);
	yaw_ = std::atan2(dir.x, dir.z);

	Quaternion yaw = QuaternionMath::AxisAngle(Vector3(0.0f, 1.0f, 0.0f), yaw_);

	transform_.rotation = yaw;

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