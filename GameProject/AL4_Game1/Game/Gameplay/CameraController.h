#pragma once
#include <NemoEngine/NemoEngine.h>

class Player;

struct Rect {
	float left = 0.0f;
	float right = 1.0f;
	float bottom = 0.0f;
	float top = 1.0f;
};

enum class Mode { kFollow, kForcedScroll };

class CameraController {
private:
	Mode mode_ = Mode::kFollow;
	NemoEngine::Camera* camera_;
	Player* target_ = nullptr;
	NemoEngine::Vector3 targetOffset_ = {0.0f, 0.0f, -15.0f};
	Rect movableArea_ = {11.0f, 88.0f, 6.0f, 20.0f};

	NemoEngine::Vector3 targetTransform;
	static inline float kInterpolationRate = 0.04f;
	static inline float kVelocityBias = 0.07f;

	static inline const Rect margin = {-6.0f, 6.0f, -6.0f, 6.0f};

	//スクロール
	static inline float kScrollSpeed = 2.0f;

	bool isScroll_ = false;

public:
	void Initialize(NemoEngine::Camera* camera);
	void Update();

	void Reset();
	void SetTarget(Player* target) { target_ = target; };
	void SetMovableArea(Rect area) { movableArea_ = area; };
	void SetIsScroll(bool isScroll) { isScroll_ = isScroll; };

	void SetMode(Mode mode) { mode_ = mode; }
	Mode GetMode() const { return mode_; }
};
