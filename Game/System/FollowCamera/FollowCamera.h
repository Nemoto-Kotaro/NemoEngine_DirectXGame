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
	Vector2 NormalizedOverflowToAngle(const Vector2& overflow) const;
	Vector2 WorldToNormalizedScreen(const Vector3& worldPosition) const;
private:
	static const inline char* className = "FollowCamera";


	const Transform* target_ = nullptr;
	static inline float kRotateSpeed = 1.0f;
	static inline Vector3 offset_ = { 0.0f,1.0f,-6.0f };

	float yaw_;
	float pitch_;

	const LockOn* lockOn_ = nullptr;

private:
	bool isZoneDisplay = true;
	// すべて 0.0～1.0 の正規化画面座標で定義する。
	ScreenZone centroidSoftZone_ = { { 0.5f, 0.5f }, { 100.0f / 1280.0f, 60.0f / 720.0f } };
	ScreenZone centroidHardZone_ = { { 0.5f, 0.5f }, { 180.0f / 1280.0f, 100.0f / 720.0f } };

	ScreenZone playerSoftZone_ = { { 0.5f, 0.70f }, { 0.40f, 0.20f } };
	ScreenZone playerHardZone_ = { { 0.5f, 0.70f }, { 0.70f, 0.34f } };

	ScreenZone enemySoftZone_ = { { 0.5f, 0.35f }, { 0.40f, 0.20f } };
	ScreenZone enemyHardZone_ = { { 0.5f, 0.35f }, { 0.70f, 0.36f } };

	float playerWeight_ = 1.0f;
	float enemyWeight_ = 1.0f;

	static inline float groupSoftSpeed_ = 10.0f;

	Sprite softZoneSprite_;
	Sprite hardZoneSprite_;
	Sprite playerSoftZoneSprite_;
	Sprite playerHardZoneSprite_;
	Sprite enemySoftZoneSprite_;
	Sprite enemyHardZoneSprite_;

	Vector3 targetLookAtOffset = { 0.0f, 1.2f, 0.0f };

	//敵とプレイヤーの画面上に収める範囲
	ScreenZone playerZone_ = { { 0.5f, 0.70f }, { 0.70f, 0.30f } };
	ScreenZone enemyZone_ = { { 0.5f, 0.35f }, { 0.70f, 0.30f } };


	Sprite reticleSprite_;
	Vector3 centroid_;
public:
	const Transform& GetTransform() const { return transform_; };
	void SetTarget(const Transform* target) { target_ = target; };
	void SetLockOn(const LockOn* lockOn) { lockOn_ = lockOn; };
};

inline void ImGuiScreenZone(const char* label, ScreenZone& zone) {
	ImGui::PushID(label);

	ImGui::SeparatorText(label);
	ImGui::DragFloat2("Center", &zone.center.x, 0.001f, 0.0f, 1.0f);
	ImGui::DragFloat2("Size", &zone.size.x, 0.001f, 0.0f, 1.0f);

	ImGui::PopID();
}
