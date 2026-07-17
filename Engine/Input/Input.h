#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <Windows.h>
#include <cstdint>
#include "Engine/Math/Math.h"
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
	Vector2 GetMouseMovement() { return preMousePoint_ - mousePoint_; };

	float GetMouseScroll() { return wheelDelta_; };

	void SetWheelDelta(float delta) { wheelDelta_ += delta; };


	bool IsPadPress(WORD button);
	bool IsPadTrigger(WORD button);
	bool IsPadRelease(WORD button);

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

	bool mouseButton_[3] = {};
	bool preMouseButton_[3] = {};

	float wheelDelta_ = 0.0f;


	XINPUT_STATE pad_{};
	XINPUT_STATE prePad_{};
	bool isPadConnect_ = false;
};



} // namespace NemoEngine