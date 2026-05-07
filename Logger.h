#pragma once
#include "Utility/StringUtility.h"
#include <fstream>


class Logger {
private:
	static std::ofstream gLogStream_;

public:
	static void Initialize();

	//ログ出力
	static void Log(const std::string& message);
};

