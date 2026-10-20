#include "Effect.h"
#include <NemoEngine/Core/Utility/Easing/Easing.h>
#include <algorithm>
#include <cmath>
#include <numbers>
using namespace NemoEngine;
Effect::Effect(Model model, Kind kind, const Vector3& position) : model_(model), kind_(kind) {
    for (auto& transform : transforms_) { transform.translate = position; }
    if (kind_ == Kind::Hit) {
        for (int i = 1; i < 3; ++i) {
            transforms_[i].scale = {0.5f, 0.1f, 1};
            transforms_[i].rotation = QuaternionMath::RotateZ(Random(0, 2 * std::numbers::pi_v<float>));
        }
    }
    for (size_t i = 0; i < model_.GetSubMeshCount(); ++i) {
        model_.GetMaterial(i).alphaMode = AlphaMode::kBlend;
    }
}
bool Effect::IsFinished() const {
    return counter_ >= (kind_ == Kind::Death ? 1.0f : kind_ == Kind::Hit ? 0.5f : 0.3f);
}
void Effect::Update() {
    counter_ += 1.0f / 60.0f;
    if (kind_ == Kind::Death) {
        for (size_t i = 0; i < transforms_.size(); ++i) {
            float angle = 2 * std::numbers::pi_v<float> * static_cast<float>(i) / 8;
            transforms_[i].translate += Vector3(std::cos(angle), std::sin(angle), 0) * 0.07f;
        }
    } else {
        const float spread = kind_ == Kind::Hit ? 0.3f : 0.1f;
        const float t = std::clamp(counter_ / spread, 0.0f, 1.0f);
        const float eased = kind_ == Kind::Hit ? Ease::InSine(t) : Ease::OutCirc(t);
        const float scale = std::lerp(kind_ == Kind::Hit ? 0.25f : 0.15f, 1.0f, eased);
        transforms_[0].scale = {scale, scale, 1};
        for (int i = 1; i < 3; ++i) { transforms_[i].scale.x = std::lerp(0.5f, 2.0f, eased); }
    }
    const float fadeStart = kind_ == Kind::Death ? 0 : kind_ == Kind::Hit ? 0.3f : 0.1f;
    const float fadeDuration = kind_ == Kind::Death ? 1.0f : 0.2f;
    const float alpha = 1 - std::clamp((counter_ - fadeStart) / fadeDuration, 0.0f, 1.0f);
    for (size_t i = 0; i < model_.GetSubMeshCount(); ++i) { model_.GetMaterial(i).color.w = alpha; }
}
void Effect::Draw() {
    const size_t count = kind_ == Kind::Death ? 8 : kind_ == Kind::Hit ? 3 : 1;
    for (size_t i = 0; i < count; ++i) { model_.Draw(transforms_[i]); }
}
