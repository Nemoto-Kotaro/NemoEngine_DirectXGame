#pragma once
#include <Windows.h>
#include <string>
#include <d3d12.h>
#include <dbghelp.h>
#include <wrl.h>
#include <dxgidebug.h>
#include <dxgi1_3.h>

struct D3DResourceLeakChecker {
	~D3DResourceLeakChecker() {
		Microsoft::WRL::ComPtr<IDXGIDebug1> debug;
		if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&debug)))) {
			debug->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_ALL);
			debug->ReportLiveObjects(DXGI_DEBUG_APP, DXGI_DEBUG_RLO_ALL);
			debug->ReportLiveObjects(DXGI_DEBUG_D3D12, DXGI_DEBUG_RLO_ALL);
		}
	}
};

//デバック用検証
bool Validate(bool condition, const std::string& message = "");

//ダンプ出力
LONG WINAPI ExportDump(EXCEPTION_POINTERS* exception);

