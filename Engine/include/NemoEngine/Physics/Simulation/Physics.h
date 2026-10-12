#pragma once
#include <NemoEngine/Math/Vector/Vector.h>
#include <NemoEngine/Math/Geometry/Geometry.h>

namespace NemoEngine {

struct Spring {
	Vector3 anchor;
	float naturalLength;
	float stiffness;
	float dampingCoefficient;
};

struct Ball {
	Vector3 position;
	Vector3 velocity;
	Vector3 acceleration;
	float mass;
	float radius;
	unsigned int color;
};

struct Pendulum {
	Vector3 anchor;
	float length;
	float angle;
	float angularVelocity;
	float angularAcceleration;
};

struct ConicalPendulum {
	Vector3 anchor;
	float length;
	float halfApexAngle;
	float angle;
	float angularVelocity;
};

namespace Physics {
	Vector3 AdvanceCircularMotion(const Vector3& center, const Vector3& offset, const Vector3& axis, float angle);

	void SimulatePendulum(Pendulum& pendulum, float deltaTime);
	Vector3 CalculatePendulumPosition(const Pendulum& pendulum);



	void SimulateConicalPendulum(ConicalPendulum& conicalPendulum, float deltaTime);
	Vector3 CalculateConicalPendulumPosition(const ConicalPendulum& conicalPendulum);

	void SimulateRepulsionBall(Ball& ball, const Plane& plane, float deltaTime, float restitution);
}

} // namespace NemoEngine