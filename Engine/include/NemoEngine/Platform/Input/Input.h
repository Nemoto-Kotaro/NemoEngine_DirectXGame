#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <Windows.h>
#include <cstdint>
#include <NemoEngine/Math/Math.h>
#include <Xinput.h>

#pragma comment(lib, "xinput9_1_0.lib")

#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

namespace NemoEngine {

enum MouseButton {
	MouseLeft,
	MouseRight,
	MouseCenter
};

// XInput のボタンをゲーム側で分かりやすく指定するための名前。
enum class PadButton : uint32_t {
	DPadUp = XINPUT_GAMEPAD_DPAD_UP,
	DPadDown = XINPUT_GAMEPAD_DPAD_DOWN,
	DPadLeft = XINPUT_GAMEPAD_DPAD_LEFT,
	DPadRight = XINPUT_GAMEPAD_DPAD_RIGHT,
	Start = XINPUT_GAMEPAD_START,
	Back = XINPUT_GAMEPAD_BACK,
	LeftStick = XINPUT_GAMEPAD_LEFT_THUMB,
	RightStick = XINPUT_GAMEPAD_RIGHT_THUMB,
	LeftShoulder = XINPUT_GAMEPAD_LEFT_SHOULDER,
	RightShoulder = XINPUT_GAMEPAD_RIGHT_SHOULDER,
	// Trigger は XInput ではアナログ値のため、Input 内でボタン入力へ変換する。
	LeftTrigger = 0x10000,
	RightTrigger = 0x20000,
	A = XINPUT_GAMEPAD_A,
	B = XINPUT_GAMEPAD_B,
	X = XINPUT_GAMEPAD_X,
	Y = XINPUT_GAMEPAD_Y
};

class Input {
public:
	void Initialize(HINSTANCE hInstance, HWND hwnd);
	void Update();
	void EndFrame();


	bool IsKeyPress(uint8_t keyNumber);
	bool IsKeyNone(uint8_t keyNumber);
	bool IsKeyTrigger(uint8_t keyNumber);
	bool IsKeyRelease(uint8_t keyNumber);

	bool IsComboTrigger(uint8_t key1, uint8_t key2);

	bool IsMousePress(MouseButton button);
	bool IsMouseNone(MouseButton button);
	bool IsMouseTrigger(MouseButton button);
	bool IsMouseRelease(MouseButton button);

	Vector2 GetMousePoint() { return mousePoint_; };
	Vector2 GetMouseMovement() { return mouseMovement_; };
	void ProcessRawInput(LPARAM lParam);

	float GetMouseScroll() { return wheelDelta_; };

	void SetWheelDelta(float delta) { wheelDelta_ += delta; };


	bool IsPadPress(PadButton button);
	bool IsPadTrigger(PadButton button);
	bool IsPadRelease(PadButton button);

	Vector2 GetLeftStick();
	Vector2 GetRightStick();
	bool IsPadConnected() { return isPadConnect_; };

private:
	Microsoft::WRL::ComPtr<IDirectInput8> directInput_ = nullptr;
	Microsoft::WRL::ComPtr<IDirectInputDevice8> keyboard_ = nullptr;
	HWND hwnd_;


	BYTE key_[256] = {};
	BYTE preKey_[256] = {};
	Vector2 mousePoint_;
	Vector2 preMousePoint_;
	Vector2 mouseMovement_;
	Vector2 pendingRawMouseMovement_;

	bool mouseButton_[3] = {};
	bool preMouseButton_[3] = {};

	float wheelDelta_ = 0.0f;


	XINPUT_STATE pad_{};
	XINPUT_STATE prePad_{};
	bool isPadConnect_ = false;
};



} // namespace NemoEngine
