#pragma once
#include "GameUI.h"

class GameResult {
public:
    enum class State { kNone, kGameOver, kClear, kRetry };

    void Initialize();
    void Start(State state);
    bool Update();
    void Draw();
    bool IsActive() const { return state_ != State::kNone; }
    const NemoEngine::Vector3& GetClearCameraOffset() const { return clearCameraOffset_; }

private:
    void DebugImGui();
    enum class VariableMode { kRegister, kApply, kWrite };
    void GlobalVariables(VariableMode mode);
    State state_ = State::kNone;
    float timer_ = 0.0f;
    float fadeInTimer_ = 0.8f;
    bool isClear_ = false;
    NemoEngine::Sprite overlay_;
    UI gameOver_;
    UI retryPrompt_;
    UI congratulations_;
    UI clear_;
    UI restartPrompt_;
    UI gameOverShadow_;
    UI clearShadow_;
    float gameOverShadowOpacity_ = 0.7f;
    float clearShadowOpacity_ = 0.55f;
    NemoEngine::Vector3 clearCameraOffset_ = {2.0f, 0.5f, -6.0f};
};
