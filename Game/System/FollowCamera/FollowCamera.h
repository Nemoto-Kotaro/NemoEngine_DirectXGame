#pragma once
#include "Engine/NemoEngine.h"
class LockOn;

//画面上の範囲の構造体(他クラスで必要になったら分ける)
struct ScreenZone {
	NemoEngine::Vector2 center;
	NemoEngine::Vector2 size;

	float Left() const { return center.x - size.x * 0.5f; }
	float Right() const { return center.x + size.x * 0.5f; }
	float Top() const { return center.y - size.y * 0.5f; }
	float Bottom() const { return center.y + size.y * 0.5f; }
	bool Contains(const NemoEngine::Vector2& point) const;
	NemoEngine::Vector2 Overflow(const NemoEngine::Vector2& point) const;
};


//追従カメラのクラス
class FollowCamera :public NemoEngine::Camera {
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
	NemoEngine::Transform GetTargetTransform() const;
	void ImGuiSetting();
	void UpdateLocked();
	void UpdateFree();

	NemoEngine::Vector2 ComputeZoneCorrectionAngle(const NemoEngine::Vector2& screenPosPixel, const ScreenZone& soft, const ScreenZone& hard, float softSpeed, float dt) const;
	NemoEngine::Vector2 NormalizedOverflowToAngle(const NemoEngine::Vector2& overflow) const;
	NemoEngine::Vector2 WorldToNormalizedScreen(const NemoEngine::Vector3& worldPosition) const;
private:
	static const inline char* className = "FollowCamera";


	const NemoEngine::Transform* target_ = nullptr;
	static inline float kRotateSpeed = 1.0f;
	static inline NemoEngine::Vector3 offset_ = { 0.0f,1.0f,-6.0f };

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

	NemoEngine::Sprite softZoneSprite_;
	NemoEngine::Sprite hardZoneSprite_;
	NemoEngine::Sprite playerSoftZoneSprite_;
	NemoEngine::Sprite playerHardZoneSprite_;
	NemoEngine::Sprite enemySoftZoneSprite_;
	NemoEngine::Sprite enemyHardZoneSprite_;

	NemoEngine::Vector3 targetLookAtOffset = { 0.0f, 1.2f, 0.0f };

	// デバッグ確認用：各対象の正規化スクリーン座標
	NemoEngine::Vector2 playerScreenPos_;
	NemoEngine::Vector2 enemyScreenPos_;
	NemoEngine::Vector2 centroidScreenPos_;

	// デバッグ確認用：各ゾーンからのはみ出し
	NemoEngine::Vector2 playerSoftOverflow_;
	NemoEngine::Vector2 playerHardOverflow_;

	NemoEngine::Vector2 enemySoftOverflow_;
	NemoEngine::Vector2 enemyHardOverflow_;

	NemoEngine::Vector2 centroidSoftOverflow_;
	NemoEngine::Vector2 centroidHardOverflow_;


	NemoEngine::Sprite reticleSprite_;
	NemoEngine::Vector3 centroid_;
public:
	const NemoEngine::Transform& GetTransform() const { return transform_; };
	void SetTarget(const NemoEngine::Transform* target) { target_ = target; };
	void SetLockOn(const LockOn* lockOn) { lockOn_ = lockOn; };
};

inline void ImGuiScreenZone(const char* label, ScreenZone& zone) {
	ImGui::PushID(label);

	ImGui::SeparatorText(label);
	ImGui::DragFloat2("Center", &zone.center.x, 0.001f, 0.0f, 1.0f);
	ImGui::DragFloat2("Size", &zone.size.x, 0.001f, 0.0f, 1.0f);

	ImGui::PopID();
}
