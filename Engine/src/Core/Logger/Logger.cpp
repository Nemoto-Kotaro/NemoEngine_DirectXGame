#include <NemoEngine/Core/Logger/Logger.h>
#include <chrono>
#include <filesystem>
#include <cassert>
#include <Windows.h>
#include "imgui.h"


namespace NemoEngine {

std::ofstream Logger::gLogStream_;
std::deque<std::string> Logger::logs_;
size_t Logger::lastLogCount = 0;

void Logger::Initialize() {
	//現在時刻を取得し、コンマ秒は不必要なので秒にする
	std::filesystem::create_directory("logs");
	std::chrono::system_clock::time_point now = std::chrono::system_clock::now();

	std::chrono::time_point<std::chrono::system_clock, std::chrono::seconds>
		nowSeconds = std::chrono::time_point_cast<std::chrono::seconds>(now);
	//日本時間に変換
	std::chrono::zoned_time localTime{ std::chrono::current_zone(),nowSeconds };
	std::string dateString = std::format("{:%Y%m%d_%H%M%S}", localTime);
	//ファイル名を時刻からつくり書き出し
	std::string logFilePath = std::string("logs/") + dateString + ".log";
	gLogStream_.open(logFilePath);
}


void Logger::Log(const std::string& message) {

	if (gLogStream_.is_open()) {
		gLogStream_ << message << std::endl;
	}

	OutputDebugStringA(message.c_str());

	logs_.push_back(message);

	if (logs_.size() > kMaxLogs) {
		logs_.pop_front();
	}
}

void Logger::ImGuiLogPush() {
#ifdef USE_IMGUI
	ImGui::Begin("Logs");

	ImGui::BeginChild("LogArea");

	bool wasAtBottom =
		ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 5.0f;

	for (const std::string& log : logs_) {
		ImGui::TextUnformatted(log.c_str());
	}

	if (wasAtBottom && lastLogCount != logs_.size()) {
		ImGui::SetScrollHereY(1.0f);
		lastLogCount = logs_.size();
	}

	ImGui::EndChild();
	ImGui::End();
#endif // USE_IMGUI

}

} // namespace NemoEngine