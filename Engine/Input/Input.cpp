#include "Input.h"
#include "Engine/Logger/Logger.h"
#include <cassert>
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

//DirectInputの初期化
void Input::Initialize(HINSTANCE hInstance, HWND hwnd) {
	Logger::Log("Input::Initialize STRAT\n");
	HRESULT hr = DirectInput8Create(hInstance, DIRECTINPUT_VERSION, IID_IDirectInput8, (void**)&directInput_, nullptr);
	assert(SUCCEEDED(hr));
	//キーボードデバイスの生成
	hr = directInput_->CreateDevice(GUID_SysKeyboard, &keyboard_, NULL);
	assert(SUCCEEDED(hr));
	//入力データ形式のセット
	hr = keyboard_->SetDataFormat(&c_dfDIKeyboard);
	assert(SUCCEEDED(hr));
	//排他制御のレベルセット
	hr = keyboard_->SetCooperativeLevel(hwnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE | DISCL_NOWINKEY);
	assert(SUCCEEDED(hr));
	Logger::Log("Input::Initialize END\n");
}

//入力の更新処理
void Input::Update() {
	memcpy(preKey_, key_, sizeof(key_));
	keyboard_->Acquire();
	keyboard_->GetDeviceState(sizeof(key_), key_);

}


///=============================
/// 入力判定関数
///=============================


bool Input::IsKeyPress(uint8_t keyNumber) {
if (key_[keyNumber]) {
	return true;
}

return false;
}

bool Input::IsKeyNone(uint8_t keyNumber) {
	if (!key_[keyNumber]) {
		return true;
	}

	return false;
}

bool Input::IsKeyTrigger(uint8_t keyNumber) {
	if (key_[keyNumber] && !preKey_[keyNumber]) {
		return true;
	}

	return false;
}

bool Input::IsKeyRelease(uint8_t keyNumber) {
	if (!key_[keyNumber] && preKey_[keyNumber]) {
		return true;
	}

	return false;
}