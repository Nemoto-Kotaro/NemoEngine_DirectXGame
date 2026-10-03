#pragma once
#include <Windows.h>
#include <cstdint>
#include <string>

namespace NemoEngine {

class Window{
private:
	HWND hwnd_ = nullptr;
	WNDCLASS wc_{};
	int32_t width_;
	int32_t height_;
	bool isResized_;
	bool isTimerResolutionRaised_ = false;

	static constexpr wchar_t kWindowClassName[] = L"CG2WindowClass";

	static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
public:

	void Initialize(int32_t width, int32_t height, bool isFullscreen, const std::wstring& windowTitle);
	void Finalize();

	bool ProcessMessage();

	HINSTANCE GetHInstance() const { return wc_.hInstance; };
	HWND GetHWND() const { return hwnd_; };
};



} // namespace NemoEngine
