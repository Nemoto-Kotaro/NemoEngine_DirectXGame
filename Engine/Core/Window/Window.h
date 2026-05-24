#pragma once
#include <Windows.h>
#include <cstdint>

class Window{
private:
	HWND hwnd_ = nullptr;
	WNDCLASS wc_{};
	int32_t width_;
	int32_t height_;
	bool isResized_;


	//クライアント領域のサイズ
public:

	void Initialize(int32_t width, int32_t height);
	void Finalize();
	void Update();

	bool ProcessMessage();

	HINSTANCE GetHInstance() const { return wc_.hInstance; };
	HWND GetHWND() const { return hwnd_; };

	int32_t GetWidth() const { return width_; };
	int32_t GetHeight() const { return height_; };
};

