#pragma once
#include <NemoEngine/NemoEngine.h>

class Fade {
public:
    enum class Status { None, FadeIn, FadeOut };
    void Initialize();
    void Start(Status status, float duration);
    void Update();
    void Draw();
    bool IsFinished() const { return counter_ >= duration_; }
private:
    NemoEngine::Sprite sprite_;
    Status status_ = Status::None;
    float counter_ = 0.0f;
    float duration_ = 0.0f;
};
