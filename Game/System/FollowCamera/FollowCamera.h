#pragma once
#include "Engine/NemoEngine.h"
class LockOn;

//画面上の範囲の構造体(他クラスで必要になったら分ける)
struct ScreenZone {
	Vector2 center;
	Vector2 size;

	float Left() const { return center.x - size.x * 0.5f; }
	float Right() const { return center.x + size.x * 0.5f; }
	float Top() const { return center.y - size.y * 0.5f; }
	float Bottom() const { return center.y + size.y * 0.5f; }
	bool Contains(const Vector2& point) const;
	Vector2 Overflow(const Vector2& point) const;
};

//追従カメラのクラス
class FollowCamera :public Camera {
public:
	void Initialize(float windowWidth, float windowHeight) override;
	void Update() override;
	void PostUpdate() override;

	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();

#ifdef _DEBUG
	void DrawDebugZone();
#endif

private:
	Transform GetTargetTransform() const;
	void ImGuiSetting();
	void UpdateLocked();
	void UpdateFree();

	Vector2 ComputeZoneCorrectionAngle(const Vector2& screenPosPixel, const ScreenZone& soft, const ScreenZone& hard, float softSpeed, float dt) const;
	Vector2 PixelOverflowToAngle(const Vector2& overflowPixel) const;
	void UpdateGroupDistance(float dt); // 今回は空。距離/FOV調整を後で入れる場所
private:
	static const inline char* className = "FollowCamera";


	const Transform* target_ = nullptr;
	static inline float kRotateSpeed = 1.0f;
	static inline Vector3 offset_ = { 0.0f,1.0f,-6.0f };

	float yaw_;
	float pitch_;

	const LockOn* lockOn_ = nullptr;

private:
	ScreenZone groupSoftZone_ = { {640.0f,240.0f},{360.0f,160.0f} };
	ScreenZone groupHardZone_ = { {640.0f,260.0f},{640.0f,320.0f} };

	float playerWeight_ = 1.0f;
	float enemyWeight_ = 1.0f;

	static inline float groupSoftSpeed_ = 10.0f;

	Sprite softZoneSprite_;
	Sprite hardZoneSprite_;
public:
	const Transform& GetTransform() const { return transform_; };
	void SetTarget(const Transform* target) { target_ = target; };
	void SetLockOn(const LockOn* lockOn) { lockOn_ = lockOn; };
};

inline void ImGuiScreenZone(const char* label, ScreenZone& zone) {
	ImGui::PushID(label);

	ImGui::SeparatorText(label);
	ImGui::DragFloat2("Center", &zone.center.x, 1.0f);
	ImGui::DragFloat2("Size", &zone.size.x, 1.0f, 0.0f);

	ImGui::PopID();
}