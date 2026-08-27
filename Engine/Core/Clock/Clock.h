#pragma once
#include <chrono>

namespace NemoEngine {

class Clock {
public:
    void Initialize();
    void Update();
	void ResetFrameTime();

    float GetDeltaTime() const { return deltaTime_; };
    float GetTotalTime() const { return totalTime_; };
    float GetFPS() const { return fps_; };

    void ImGuiDebugDraw();

private:
    float deltaTime_ = 0.0f;
    float totalTime_ = 0.0f;

    float fps_ = 0.0f;
    int frameCount_ = 0;
    float accumulatedTime_ = 0.0f;

    std::chrono::steady_clock::time_point lastTime_;
};



} // namespace NemoEngine
