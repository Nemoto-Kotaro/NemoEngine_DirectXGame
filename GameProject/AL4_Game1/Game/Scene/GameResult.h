#pragma once
#include <NemoEngine/Assets/Sprite/Sprite.h>

class GameResult {
public:
    enum class State { kNone, kGameOver, kClear, kRetry };

    void Initialize();
    void Start(State state);
    bool Update();
    void Draw();
    bool IsActive() const { return state_ != State::kNone; }

private:
    State state_ = State::kNone;
    float timer_ = 0.0f;
    float fadeInTimer_ = 0.8f;
    NemoEngine::Sprite overlay_;
    NemoEngine::Sprite firstLetter_;
    NemoEngine::Sprite secondLetter_;
    NemoEngine::Sprite retryPrompt_;
};
