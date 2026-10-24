#include "Clock.h"
#include <Windows.h>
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
		const auto frameDuration = std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(1.0 / targetFPS_));
		const auto nextFrameTime = lastTime_ + frameDuration;
		constexpr auto spinMargin = std::chrono::milliseconds(2);

		const auto beforeWait = std::chrono::steady_clock::now();
		if (beforeWait >= nextFrameTime) {
			//遅れている回数を増やす
			++pacingThisSecond_.lateBeforeWait;
		} else {
			// Sleepの起床遅れを見込み、目標時刻の手前で起きる
			const auto sleepUntil = nextFrameTime - spinMargin;
			if (beforeWait < sleepUntil) {
				//目標時刻までスレッドを休ませる
				std::this_thread::sleep_until(sleepUntil);
				const auto wakeTime = std::chrono::steady_clock::now();
				if (wakeTime > nextFrameTime) {
					//休みすぎたら記録する
					++pacingThisSecond_.sleepMisses;
					const float missMs = std::chrono::duration<float, std::milli>(wakeTime - nextFrameTime).count();
					if (missMs > pacingThisSecond_.maxSleepMissMs) {
						pacingThisSecond_.maxSleepMissMs = missMs;
					}
				}
			}

			// 最後の短い区間はSleepせず、目標時刻まで待つ
			while (std::chrono::steady_clock::now() < nextFrameTime) {
				YieldProcessor();
			}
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
		pacingLastSecond_ = pacingThisSecond_;

		frameCount_ = 0;
		accumulatedTime_ = 0.0f;
		pacingThisSecond_ = {};
	}
}

void Clock::ResetFrameTime() {
	lastTime_ = std::chrono::steady_clock::now();
	deltaTime_ = 0.0f;
}


void Clock::ImGuiDebugDraw() {
#ifdef USE_IMGUI
	ImGui::Begin("TimeCheck");
	ImGui::Text("deltaTime: %.4f", GetDeltaTime());
	ImGui::Text("totalTime: %.4f", totalTime_);
	ImGui::Text("FPS: %.4f", fps_);
	ImGui::Text("Limiter late before wait: %d / sec", pacingLastSecond_.lateBeforeWait);
	ImGui::Text("Sleep missed deadline: %d / sec (max %.3f ms)",
		pacingLastSecond_.sleepMisses, pacingLastSecond_.maxSleepMissMs);
	ImGui::End();

#endif // USE_IMGUI

}

} // namespace NemoEngine
