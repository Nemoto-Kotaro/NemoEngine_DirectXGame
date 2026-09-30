#include "FadeInOut.h"
#include <NemoEngine/NemoEngine.h>
#include <algorithm>

namespace NemoEngine {

void FadeInOut::StartFadeOut(const FadeInOutSetting& setting) {
	setting_ = setting;
	phase_ = Phase::kFadeOut;
	timer_ = 0.0f;
}

void FadeInOut::StartFadeIn(const FadeInOutSetting& setting) {
	setting_ = setting;
	StartFadeIn();
}

void FadeInOut::StartFadeIn() {
	phase_ = Phase::kFadeIn;
	timer_ = 0.0f;
}

void FadeInOut::Finish() {
	phase_ = Phase::kNone;
	timer_ = 0.0f;
}

void FadeInOut::Update() {
	if (!IsActive()) {
		return;
	}

	timer_ += GetDeltaTime();
}

void FadeInOut::Draw() {
	if (!IsActive()) {
		return;
	}

	if (!sprite_) {
		sprite_ = std::make_unique<Sprite>();
		sprite_->texture_ = GetWhiteTexture1x1();
		sprite_->material_.psoName = "Transparent";
	}

	Vector4 color = setting_.color;
	color.w *= GetAlpha();
	sprite_->material_.color = color;
	const Vector2 resolution = GetResolution();
	const Transform2D transform = {
		.scale{ resolution.x, resolution.y },
		.rotation{ 0.0f },
		.position{ resolution.x * 0.5f, resolution.y * 0.5f },
	};
	DrawSprite(*sprite_, transform);
}

bool FadeInOut::IsFinished() const {
	if (phase_ == Phase::kFadeOut) {
		return timer_ >= setting_.fadeOutTime;
	}

	if (phase_ == Phase::kFadeIn) {
		return timer_ >= setting_.fadeInTime;
	}

	return false;
}

bool FadeInOut::ShouldPauseCurrentScene() const {
	return IsFadeOut() && setting_.pauseCurrentSceneDuringFadeOut;
}

bool FadeInOut::ShouldPauseNextScene() const {
	return IsFadeIn() && setting_.pauseNextSceneDuringFadeIn;
}

float FadeInOut::GetAlpha() const {
	const float duration = IsFadeOut() ? setting_.fadeOutTime : setting_.fadeInTime;
	const float progress = duration <= 0.0f ? 1.0f : std::clamp(timer_ / duration, 0.0f, 1.0f);
	const EaseSelect& easing = IsFadeOut() ? setting_.fadeOutEasing : setting_.fadeInEasing;
	const Easing easingEvaluator(easing.type, easing.mode);
	const float easedProgress = easingEvaluator.Evaluate(progress);
	return IsFadeOut() ? easedProgress : 1.0f - easedProgress;
}

} // namespace NemoEngine
