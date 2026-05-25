#include "Window.h"
#include "Engine/Logger/Logger.h"

#ifdef USE_IMGUI
#include "externals/imgui/imgui_impl_win32.h"
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
#endif // USE_IMGUI


//==========プロトタイプ宣言==========

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

//==========初期化と終了==========

void Window::Initialize(int32_t width, int32_t height) {
	Logger::Log("Window::Initialize START\n");
	//ウィンドウプロシージャ
	wc_.lpfnWndProc = WindowProc;
	//ウィンドウクラス名
	wc_.lpszClassName = L"CG2WindowClass";
	//インスタンスハンドル
	wc_.hInstance = GetModuleHandle(nullptr);
	//カーソル
	wc_.hCursor = LoadCursor(nullptr, IDC_ARROW);

	//ウィンドウクラスを登録
	RegisterClass(&wc_);

	uint32_t screenWidth = GetSystemMetrics(SM_CXSCREEN);
	uint32_t screenHeight = GetSystemMetrics(SM_CYSCREEN);

	//ウィンドウサイズの構造体にクライアント領域を入れる
	RECT wrc = { 0,0,width,height };
	//クライアント領域をもとに実際のサイズにwrcを変更してもらう
	AdjustWindowRect(&wrc, WS_OVERLAPPEDWINDOW, false);

	hwnd_ = CreateWindow(
		wc_.lpszClassName,
		L"CG2",
		WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		wrc.right - wrc.left,
		wrc.bottom - wrc.top,
		nullptr,
		nullptr,
		wc_.hInstance,
		nullptr
	);

	ShowWindow(hwnd_, SW_SHOW);


	width_ = width;
	height_ = height;
	isResized_ = false;

	Logger::Log("Window::Initialize END\n");
}


void Window::Finalize() {
	CloseWindow(hwnd_);
}


//==========メッセージを処理==========

bool Window::ProcessMessage() {
	MSG msg{};

	if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {

		TranslateMessage(&msg);

		DispatchMessage(&msg);

		if (msg.message == WM_QUIT) {
			return false;
		}
	}

	return true;
}


//==========サイズチェック==========

void Window::Update() {
	RECT clientRect;
	GetClientRect(hwnd_, &clientRect); // 外枠を無視した純粋な中身のサイズ
	width_ = clientRect.right - clientRect.left;
	height_ = clientRect.bottom - clientRect.top;
}



//==========関数定義==========

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {

#ifdef USE_IMGUI
	if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) {
		return true;
	}
#endif // USE_IMGUI

	//メッセージに応じてゲームの処理を行う

	switch (msg) {
		//ウィンドウが破棄された
		case WM_DESTROY:
		//OSにアプリ終了を伝える
		PostQuitMessage(0);
		return 0;
	}

	//標準のメッセージ処理を行う
	return DefWindowProc(hwnd, msg, wparam, lparam);
}

