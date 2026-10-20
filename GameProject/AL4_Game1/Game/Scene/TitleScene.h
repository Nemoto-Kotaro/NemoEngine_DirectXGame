#pragma once
#include <NemoEngine/NemoEngine.h>
#include "Game/Gameplay/Fade.h"
class TitleScene : public NemoEngine::BaseScene {
    void Initialize() override;
    void Update() override;
    void Draw() override;
    NemoEngine::Model playerModel_, titleModel_;
    NemoEngine::Transform playerTransform_, titleTransform_;
    Fade fade_;
    enum class Phase { FadeIn, Main, FadeOut };
    Phase phase_ = Phase::FadeIn;
    float swayTimer_ = 0;
};
