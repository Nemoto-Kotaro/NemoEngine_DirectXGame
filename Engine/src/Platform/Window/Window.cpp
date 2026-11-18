#include "Window.h"
#include <NemoEngine/Core/Logger/Logger.h>
#include "Core/EngineCore/EngineCore.h"
#include <mmsystem.h>
#include <cassert>



#pragma comment(lib, "winmm.lib")

#ifdef USE_IMGUI
#include "externals/imgui/imgui_impl_win32.h"
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
#endif // USE_IMGUI
namespace NemoEngine {


//==========初期化と終了==========

void Window::Initialize(int32_t width, int32_t height, bool isFullscreen, const std::wstring& windowTitle) {
	Logger::Log("Window::SceneInitialize START\n");
	// フレーム待機の精度を上げる。Finalizeで必ず元に戻す。
	isTimerResolutionRaised_ = timeBeginPeriod(1) == TIMERR_NOERROR;
	assert(isTimerResolutionRaised_);

	//ウィンドウプロシージャ
	wc_.lpfnWndProc = &Window::WindowProc;
	//ウィンドウクラス名
	wc_.lpszClassName = kWindowClassName;
	//インスタンスハンドル
	wc_.hInstance = GetModuleHandle(nullptr);
	//カーソル
	wc_.hCursor = LoadCursor(nullptr, IDC_ARROW);

	//ウィンドウクラスを登録
	RegisterClass(&wc_);

	DWORD windowStyle = isFullscreen ? WS_POPUP : WS_OVERLAPPEDWINDOW;

	//ウィンドウサイズの構造体にクライアント領域を入れる
	RECT wrc = { 0,0,width,height };
	//クライアント領域をもとに実際のサイズにwrcを変更してもらう
	AdjustWindowRect(&wrc, windowStyle, false);

	hwnd_ = CreateWindow(
		wc_.lpszClassName,
		windowTitle.c_str(),
		windowStyle,
		isFullscreen ? 0 : CW_USEDEFAULT,
		isFullscreen ? 0 : CW_USEDEFAULT,
		wrc.right - wrc.left,
		wrc.bottom - wrc.top,
		nullptr,
		nullptr,
		wc_.hInstance,
		nullptr
	);

	ShowWindow(hwnd_, SW_SHOW);

	Logger::Log("Window::SceneInitialize END\n");
}



void Window::Finalize() {
	if (isTimerResolutionRaised_) {
		const MMRESULT result = timeEndPeriod(1);
		assert(result == TIMERR_NOERROR);
		isTimerResolutionRaised_ = false;
	}

	CloseWindow(hwnd_);
}


//==========メッセージを処理==========

WindowSize Window::GetClientSize() const {
	RECT rect{};
	if (IsIconic(hwnd_) || !GetClientRect(hwnd_, &rect)) {
		return { 0, 0 };
	}
	return { rect.right - rect.left, rect.bottom - rect.top };
}

bool Window::ProcessMessage() {
	MSG msg{};

	while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);

		if (msg.message == WM_QUIT) {
			return false;
		}

	}

	return true;
}


//==========関数定義==========

LRESULT CALLBACK Window::WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
	if (msg == WM_INPUT) {
		EngineCore::GetInput()->ProcessRawInput(lparam);

#ifdef USE_IMGUI
		::ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam);
#endif // USE_IMGUI
		return DefWindowProc(hwnd, msg, wparam, lparam);
	}

#ifdef USE_IMGUI
	if (::ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) {
		return true;
	}

#endif // USE_IMGUI

	//メッセージに応じてゲームの処理を行う

	switch (msg) {
		case WM_MOUSEWHEEL:
		{
			short delta =
				GET_WHEEL_DELTA_WPARAM(wparam);

			EngineCore::GetInput()->SetWheelDelta(
				static_cast<float>(delta)
			);

			return 0;
		}

		//ウィンドウが破棄された
		case WM_DESTROY:
		//OSにアプリ終了を伝える
		PostQuitMessage(0);
		return 0;
	}

	//標準のメッセージ処理を行う
	return DefWindowProc(hwnd, msg, wparam, lparam);
}



} // namespace NemoEngine
