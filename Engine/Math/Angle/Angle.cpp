#include "Angle.h"

#include <numbers>

namespace AngleMath {

	float DegreeToRadian(float degree) {
		return degree * std::numbers::pi_v<float> / 180.0f;
	}

	float RadianToDegree(float radian) {
		return radian * 180.0f / std::numbers::pi_v<float>;
	}

}