#pragma once
#include <chrono>

namespace NemoEngine {

class Clock {
public:
    void Initialize();
	// 目標FPSまで待機してから、このフレームの経過時間を更新する。
    void BeginFrame();
	void ResetFrameTime();
	void SetTargetFPS(double targetFPS) { targetFPS_ = targetFPS; }

    float GetDeltaTime() const { return deltaTime_; };
    float GetTotalTime() const { return totalTime_; };
    float GetFPS() const { return fps_; };

    void ImGuiDebugDraw();

private:
    struct FramePacingStats {
        int lateBeforeWait = 0;
        int sleepMisses = 0;
        float maxSleepMissMs = 0.0f;
    };

    float deltaTime_ = 0.0f;
    float totalTime_ = 0.0f;

    float fps_ = 0.0f;
    int frameCount_ = 0;
    float accumulatedTime_ = 0.0f;
    FramePacingStats pacingThisSecond_;
    FramePacingStats pacingLastSecond_;
	// 0以下にするとフレーム制限を無効化する。
	double targetFPS_ = 60.0;

    std::chrono::steady_clock::time_point lastTime_;
};



} // namespace NemoEngine
