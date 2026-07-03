#include "TimedCall.h"
#include "Engine/NemoEngine.h"

TimedCall::TimedCall(std::function<void()> func, float time) {
	func_ = func;
	time_ = time;
}

void TimedCall::Update() {
	if (isFinished_) {
		return;
	}

	

	time_ -= NemoEngine::GetDeltaTime();
	if (time_ <= 0.0f) {
		isFinished_ = true;
		func_();
	}


}