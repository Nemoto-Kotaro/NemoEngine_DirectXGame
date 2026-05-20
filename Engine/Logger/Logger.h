#pragma once
#include <fstream>
#include <format>
#include "Engine/Utility/StringUtility/StringUtility.h"


class Logger {
private:
	static std::ofstream gLogStream_;

public:
	static void Initialize();

	//ログ出力
	static void Log(const std::string& message);
};

