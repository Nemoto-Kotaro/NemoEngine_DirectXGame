#define NOMINMAX
#include "Fade.h"
#include <algorithm>
using namespace NemoEngine;
void Fade::Initialize() {
    sprite_.SetTexture(GetWhiteTexture1x1());
    sprite_.SetAnchorPoint({0, 0});
    sprite_.GetTransform().scale = GetResolution();
    sprite_.material_.color = {0, 0, 0, 1};
}
void Fade::Start(Status status, float duration) {
    status_ = status;
    duration_ = std::max(0.0f, duration);
    counter_ = 0.0f;
    sprite_.material_.color.w = status == Status::FadeIn ? 1.0f : 0.0f;
}
void Fade::Update() {
    counter_ = std::min(counter_ + GetDeltaTime(), duration_);
    const float t = duration_ > 0 ? counter_ / duration_ : 1.0f;
    sprite_.material_.color.w = status_ == Status::FadeIn ? 1.0f - t : t;
}
void Fade::Draw() { if (status_ != Status::None) { sprite_.Draw(); } }
