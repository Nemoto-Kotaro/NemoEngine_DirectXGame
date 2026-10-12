#pragma once
#include <fstream>
#include <format>
#include <deque>
#include <cstdint>
#include <NemoEngine/Core/Utility/StringUtility/StringUtility.h>


namespace NemoEngine {

class Logger {
private:
	static std::ofstream gLogStream_;

	static std::deque<std::string> logs_;
	static const size_t kMaxLogs = 500; 
	static size_t lastLogCount;

public:
	static void Initialize();
	//ログ出力
	static void Log(const std::string& message);
	static void ImGuiLogPush();
};



} // namespace NemoEngine