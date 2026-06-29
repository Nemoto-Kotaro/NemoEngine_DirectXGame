#pragma once
#include <functional>

class TimedCall {
public:
	TimedCall(std::function<void()> func,float time);

	void Update();
	bool IsFinished() { return isFinished_; }
private:
	float time_;
	std::function<void()> func_;
	bool isFinished_ = false;
};

