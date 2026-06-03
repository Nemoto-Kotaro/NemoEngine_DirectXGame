#include "Input.h"
#include "Engine/Logger/Logger.h"
#include <cassert>
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

//DirectInputの初期化
void Input::Initialize(HINSTANCE hInstance, HWND hwnd) {
	Logger::Log("Input::SceneInitialize STRAT\n");
	hwnd_ = hwnd;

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
	Logger::Log("Input::SceneInitialize END\n");
}

//入力の更新処理
void Input::Update() {
	memcpy(preKey_, key_, sizeof(key_));
	keyboard_->Acquire();
	keyboard_->GetDeviceState(sizeof(key_), key_);

	POINT point;
	GetCursorPos(&point);

	ScreenToClient(hwnd_, &point);
	preMousePoint_ = mousePoint_;
	mousePoint_.x = static_cast<float>(point.x);
	mousePoint_.y = static_cast<float>(point.y);

	memcpy(preMouseButton_, mouseButton_, sizeof(mouseButton_));
	mouseButton_[MouseLeft] = GetAsyncKeyState(VK_LBUTTON) & 0x8000;
	mouseButton_[MouseRight] = GetAsyncKeyState(VK_RBUTTON) & 0x8000;
	mouseButton_[MouseCenter] = GetAsyncKeyState(VK_MBUTTON) & 0x8000;


}


void  Input::EndFrame() {
	wheelDelta_ = 0.0f;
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
	return!key_[keyNumber];
}

bool Input::IsKeyTrigger(uint8_t keyNumber) {
	return key_[keyNumber] && !preKey_[keyNumber];
}



bool Input::IsKeyRelease(uint8_t keyNumber) {
	return !key_[keyNumber] && preKey_[keyNumber];
}


bool Input::IsComboTrigger(uint8_t key1, uint8_t key2) {
	return (IsKeyTrigger(key1) && IsKeyPress(key2)) ||
		(IsKeyTrigger(key2) && IsKeyPress(key1) ||
		(IsKeyTrigger(key1) && IsKeyTrigger(key2)));
}



bool Input::IsMousePress(MouseButton button) {
	return mouseButton_[button];
}

bool Input::IsMouseNone(MouseButton button) {
	return !mouseButton_[button];
}

bool Input::IsMouseTrigger(MouseButton button) {
	return mouseButton_[button] && !preMouseButton_[button];
}

bool Input::IsMouseRelease(MouseButton button) {
	return !mouseButton_[button] && preMouseButton_[button];
}