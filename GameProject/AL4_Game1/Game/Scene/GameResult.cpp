#include "GameResult.h"
#include <NemoEngine/NemoEngine.h>
#include <algorithm>

using namespace NemoEngine;

void GameResult::Initialize() {
    overlay_.SetTexture(GetWhiteTexture1x1());
    overlay_.material_.color = {0.0f, 0.0f, 0.0f, 1.0f};
    retryPrompt_.LoadTexture("resources/Textures/Result/GameOverKeybordButton.png");
}

void GameResult::Start(State state) {
    if (IsActive() || (state != State::kGameOver && state != State::kClear)) return;
    state_ = state;
    timer_ = 0.0f;
    firstLetter_.LoadTexture(state == State::kClear ? "resources/Textures/Result/ClearKe.png" : "resources/Textures/Result/GameOverMa.png");
    secondLetter_.LoadTexture(state == State::kClear ? "resources/Textures/Result/ClearTi.png" : "resources/Textures/Result/GameOverKe.png");
}

bool GameResult::Update() {
    fadeInTimer_ = (std::max)(0.0f, fadeInTimer_ - GetDeltaTime());
    if (!IsActive()) return false;
    timer_ += GetDeltaTime();
    if (state_ == State::kRetry) return timer_ >= 0.65f;
    if (timer_ >= 2.3f && (IsKeyTrigger(DIK_SPACE) || IsPadTrigger(PadButton::A))) {
        state_ = State::kRetry;
        timer_ = 0.0f;
    }
    return false;
}

void GameResult::Draw() {
    const Vector2 resolution = GetResolution();
    Transform2D transform;
    transform.position = {resolution.x * 0.5f, resolution.y * 0.5f};
    transform.scale = resolution;
    if (IsActive()) {
        overlay_.material_.color.w = state_ == State::kRetry ? 0.7f : 0.7f * std::clamp(timer_ / 0.65f, 0.0f, 1.0f);
        DrawSprite(overlay_, transform);
        const float displayTime = state_ == State::kRetry ? 3.0f : timer_;
        auto drawLetter = [&](Sprite& sprite, float delay) {
            const float t = std::clamp((displayTime - delay) / 0.5f, 0.0f, 1.0f);
            const float eased = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
            sprite.material_.color.w = eased;
            Transform2D letterTransform = transform;
            letterTransform.scale = {resolution.x * (1.12f - 0.12f * eased), resolution.y * (1.12f - 0.12f * eased)};
            DrawSprite(sprite, letterTransform);
        };
        drawLetter(firstLetter_, 0.65f);
        drawLetter(secondLetter_, 1.25f);
        retryPrompt_.material_.color.w = std::clamp((displayTime - 2.3f) / 0.7f, 0.0f, 1.0f);
        DrawSprite(retryPrompt_, transform);
    }
    const float fadeAlpha = state_ == State::kRetry ? std::clamp(timer_ / 0.65f, 0.0f, 1.0f) : fadeInTimer_ / 0.8f;
    if (fadeAlpha > 0.0f) {
        overlay_.material_.color.w = fadeAlpha;
        DrawSprite(overlay_, transform);
    }
}
