#include "Clock.h"
#include <thread>

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#endif // USE_IMGUI


namespace NemoEngine {

void Clock::Initialize() {
	lastTime_ = std::chrono::steady_clock::now();
}

void Clock::BeginFrame() {
	if (targetFPS_ > 0.0) {
		const auto frameDuration = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
			std::chrono::duration<double>(1.0 / targetFPS_));
		const auto nextFrameTime = lastTime_ + frameDuration;

		if (std::chrono::steady_clock::now() < nextFrameTime) {
			std::this_thread::sleep_until(nextFrameTime);
		}
	}

	const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
	deltaTime_ = std::chrono::duration<float>(now - lastTime_).count();
	totalTime_ += deltaTime_;
	lastTime_ = now;


	frameCount_++;
	accumulatedTime_ += deltaTime_;

	if (accumulatedTime_ >= 1.0f) {
		fps_ = static_cast<float>(frameCount_) / accumulatedTime_;

		frameCount_ = 0;
		accumulatedTime_ = 0.0f;
	}
}

void Clock::ResetFrameTime() {
	lastTime_ = std::chrono::steady_clock::now();
	deltaTime_ = 0.0f;
}


void Clock::ImGuiDebugDraw() {
#ifdef USE_IMGUI
	ImGui::Begin("TimeCheck");
	ImGui::Text("deltaTime: %.4f", deltaTime_);
	ImGui::Text("totalTime: %.4f", totalTime_);
	ImGui::Text("FPS: %.4f", fps_);
	ImGui::End();

#endif // USE_IMGUI

}

} // namespace NemoEngine
