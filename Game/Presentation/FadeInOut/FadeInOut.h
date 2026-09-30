#pragma once
#include <NemoEngine/Assets/Sprite/Sprite.h>
#include <NemoEngine/Math/Math.h>
#include <NemoEngine/Core/Utility/Easing/Easing.h>
#include <memory>

namespace NemoEngine {

//=============フェード設定=============
struct FadeInOutSetting {
	float fadeOutTime = 0.65f;
	float fadeInTime = 0.80f;
	Vector4 color = { 0.0f, 0.0f, 0.0f, 1.0f };
	EaseSelect fadeOutEasing = { SINE, EASE_IN };
	EaseSelect fadeInEasing = { SINE, EASE_OUT };
	bool pauseCurrentSceneDuringFadeOut = true;
	bool pauseNextSceneDuringFadeIn = false;
};

//=============画面フェード=============
class FadeInOut {
public:
	enum class Phase {
		kNone,
		kFadeOut,
		kFadeIn,
	};

	void StartFadeOut(const FadeInOutSetting& setting);
	void StartFadeIn(const FadeInOutSetting& setting);
	void StartFadeIn();
	void Finish();
	void Update();
	void Draw();

	bool IsActive() const { return phase_ != Phase::kNone; }
	bool IsFadeOut() const { return phase_ == Phase::kFadeOut; }
	bool IsFadeIn() const { return phase_ == Phase::kFadeIn; }
	bool IsFinished() const;
	bool ShouldPauseCurrentScene() const;
	bool ShouldPauseNextScene() const;
	const FadeInOutSetting& GetSetting() const { return setting_; }

private:
	float GetAlpha() const;

	FadeInOutSetting setting_{};
	Phase phase_ = Phase::kNone;
	float timer_ = 0.0f;
	std::unique_ptr<Sprite> sprite_;
};

} // namespace NemoEngine
