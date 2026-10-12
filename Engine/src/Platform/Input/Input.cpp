#include <NemoEngine/Platform/Input/Input.h>
#include <NemoEngine/Core/Logger/Logger.h>
#include <cassert>
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

//DirectInputの初期化
namespace NemoEngine {

namespace {
	bool IsPadButtonDown(const XINPUT_GAMEPAD& gamepad, PadButton button) {
		switch (button) {
		case PadButton::LeftTrigger:
			return gamepad.bLeftTrigger >= XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
		case PadButton::RightTrigger:
			return gamepad.bRightTrigger >= XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
		default:
			return (gamepad.wButtons & static_cast<WORD>(button)) != 0;
		}

	}

}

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

	RAWINPUTDEVICE rawMouse{};
	rawMouse.usUsagePage = 0x01;
	rawMouse.usUsage = 0x02;
	rawMouse.dwFlags = 0;
	rawMouse.hwndTarget = hwnd_;
	const BOOL isRawInputRegistered = RegisterRawInputDevices(&rawMouse, 1, sizeof(rawMouse));
	assert(isRawInputRegistered == TRUE);

	POINT point{};
	GetCursorPos(&point);
	ScreenToClient(hwnd_, &point);
	mousePoint_ = { static_cast<float>(point.x), static_cast<float>(point.y) };
	preMousePoint_ = mousePoint_;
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
	// Raw Inputは現在位置ではなく、OSが通知した移動量をフレーム内で合算する。
	// 従来のGetMouseMovementと同じ符号になるよう反転して公開する。
	mouseMovement_ = { -pendingRawMouseMovement_.x, -pendingRawMouseMovement_.y };
	pendingRawMouseMovement_ = {};

	memcpy(preMouseButton_, mouseButton_, sizeof(mouseButton_));
	mouseButton_[MouseLeft] = GetAsyncKeyState(VK_LBUTTON) & 0x8000;
	mouseButton_[MouseRight] = GetAsyncKeyState(VK_RBUTTON) & 0x8000;
	mouseButton_[MouseCenter] = GetAsyncKeyState(VK_MBUTTON) & 0x8000;


	// XInput更新
	prePad_ = pad_;

	DWORD result = XInputGetState(0, &pad_);

	if (result != ERROR_SUCCESS) {
		pad_ = {}; isPadConnect_ = false;
	} else {
		isPadConnect_ = true;
	}

}

void Input::ProcessRawInput(LPARAM lParam) {
	RAWINPUT rawInput{};
	UINT rawInputSize = sizeof(rawInput);
	const UINT readSize = GetRawInputData(
		reinterpret_cast<HRAWINPUT>(lParam),
		RID_INPUT,
		&rawInput,
		&rawInputSize,
		sizeof(RAWINPUTHEADER));
	if (readSize == static_cast<UINT>(-1) || rawInput.header.dwType != RIM_TYPEMOUSE) {
		return;
	}

	if ((rawInput.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) != 0) {
		return;
	}

	pendingRawMouseMovement_.x += static_cast<float>(rawInput.data.mouse.lLastX);
	pendingRawMouseMovement_.y += static_cast<float>(rawInput.data.mouse.lLastY);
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


bool Input::IsPadPress(PadButton button) {
	return IsPadButtonDown(pad_.Gamepad, button);
}


bool Input::IsPadTrigger(PadButton button) {
	return IsPadButtonDown(pad_.Gamepad, button) && !IsPadButtonDown(prePad_.Gamepad, button);
}


bool Input::IsPadRelease(PadButton button) {
	return !IsPadButtonDown(pad_.Gamepad, button) && IsPadButtonDown(prePad_.Gamepad, button);
}


Vector2 Input::GetLeftStick() {

	float x = pad_.Gamepad.sThumbLX / 32767.0f;
	float y = pad_.Gamepad.sThumbLY / 32767.0f;

	if (std::abs(pad_.Gamepad.sThumbLX) < XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) {
		x = 0.0f;
	}

	if (std::abs(pad_.Gamepad.sThumbLY) < XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) {
		y = 0.0f;
	}

	return { x,y };
}

Vector2 Input::GetRightStick() {

	float x = pad_.Gamepad.sThumbRX / 32767.0f;
	float y = pad_.Gamepad.sThumbRY / 32767.0f;

	if (std::abs(pad_.Gamepad.sThumbRX) < XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE) {
		x = 0.0f;
	}

	if (std::abs(pad_.Gamepad.sThumbRY) < XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE) {
		y = 0.0f;
	}

	return { x,y };
}

} // namespace NemoEngine
