#include <NemoEngine/Physics/Simulation/Physics.h>
#include <cmath>
#include <numbers>
#include <NemoEngine/Math/Quaternion/Quaternion.h>
#include <NemoEngine/Physics/Collision/CollisionCheck.h>
#include <NemoEngine/Physics/Collision/CollisionInformation.h>

namespace NemoEngine {

namespace Physics {
	Vector3 AdvanceCircularMotion(const Vector3& center, const Vector3& offset, const Vector3& axis,float angle) {
		Quaternion  rotation = QuaternionMath::AxisAngle(Vector3Math::Normalize(axis), angle);
		return  center + QuaternionMath::RotateVector(rotation, offset);
	}

	void SimulatePendulum(Pendulum& pendulum, float deltaTime) {
		pendulum.angularAcceleration = -(9.8f / pendulum.length) * std::sin(pendulum.angle);
		pendulum.angularVelocity += pendulum.angularAcceleration * deltaTime;
		pendulum.angle += pendulum.angularVelocity * deltaTime;
	}


	Vector3 CalculatePendulumPosition(const Pendulum& pendulum) {
		Vector3 point;
		point.x = pendulum.anchor.x + std::sin(pendulum.angle) * pendulum.length;
		point.y = pendulum.anchor.y - std::cos(pendulum.angle) * pendulum.length;
		point.z = pendulum.anchor.z;

		return point;
	}



	void SimulateConicalPendulum(ConicalPendulum& conicalPendulum, float deltaTime) {
		conicalPendulum.angularVelocity = std::sqrt(9.8f / (conicalPendulum.length * std::cos(conicalPendulum.halfApexAngle)));
		conicalPendulum.angle += conicalPendulum.angularVelocity * deltaTime;
	}

	Vector3 CalculateConicalPendulumPosition(const ConicalPendulum& conicalPendulum) {
		float radius = std::sin(conicalPendulum.halfApexAngle) * conicalPendulum.length;
		float height = std::cos(conicalPendulum.halfApexAngle) * conicalPendulum.length;
		Vector3 point;
		point.x = conicalPendulum.anchor.x + std::cos(conicalPendulum.angle) * radius;
		point.y = conicalPendulum.anchor.y - height;
		point.z = conicalPendulum.anchor.z - std::sin(conicalPendulum.angle) * radius;
		return point;
	}


	void SimulateRepulsionBall(Ball& ball, const Plane& plane, float deltaTime, float restitution) {
		Vector3 prePos = ball.position;
		ball.velocity += ball.acceleration * deltaTime;
		ball.position += ball.velocity * deltaTime;

		Segment capsuleSeg = { prePos,  ball.position - prePos };
		Capsule capsule = Capsule(capsuleSeg, ball.radius);
		if (Intersects(capsule, plane)) {
			Vector3 hitPoint = CalculateIntersectionPoint(capsule, plane);
			ball.position = hitPoint + plane.normal * ball.radius;
			Vector3 reflected = Vector3Math::Reflect(ball.velocity, plane.normal);
			Vector3 projectToNormal = Vector3Math::Project(reflected, plane.normal);
			Vector3 movingDirection = reflected - projectToNormal;
			ball.velocity = projectToNormal * restitution + movingDirection;
		}
	}
}

} // namespace NemoEngine