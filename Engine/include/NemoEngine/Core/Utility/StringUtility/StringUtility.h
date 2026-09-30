#pragma once
#include <string>

//文字変換
namespace NemoEngine {

std::wstring ConvertString(const std::string& str);
std::string ConvertString(const std::wstring& str);

} // namespace NemoEngine