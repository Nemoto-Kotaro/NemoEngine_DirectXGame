#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <Windows.h>
#include <cstdint>

#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

class Input {
public:
	void Initialize(HINSTANCE hInstance,HWND hwnd);
	void Update();


	bool IsKeyPress(uint8_t keyNumber);
	bool IsKeyNone(uint8_t keyNumber);
	bool IsKeyTrigger(uint8_t keyNumber);
	bool IsKeyRelease(uint8_t keyNumber);

private:
	Microsoft::WRL::ComPtr<IDirectInput8> directInput_ = nullptr;
	Microsoft::WRL::ComPtr<IDirectInputDevice8> keyboard_ = nullptr;


	BYTE key_[256] = {};
	BYTE preKey_[256] = {};
};

