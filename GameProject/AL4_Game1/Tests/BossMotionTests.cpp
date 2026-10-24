#include "Game/Object/Boss/BossMotion.h"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace NemoEngine;

void CheckHoming() {
    for (float initialZ : {-1.0f, 1.0f}) {
        for (float deltaTime : {1.0f / 60.0f, 1.0f / 30.0f, 0.1f}) {
            for (const Vector3 target : {Vector3{-0.65f, 0.65f, 0.65f}, Vector3{0.0f, 0.0f, -2.0f}, Vector3{0.0f, 2.0f, 0.0f}}) {
                Vector3 position{2.0f, 0.0f, 0.0f};
                Quaternion heading = QuaternionMath::LookRotation({0.0f, 0.0f, initialZ}, {0.0f, 1.0f, 0.0f});
                const Quaternion initialHeading = heading;
                bool hasArrived = BossMotion::Homing(position, heading, target, 8.0f, 6.0f, 0.05f, deltaTime);
                assert(position.z * initialZ > 0.0f);
                assert(QuaternionMath::Angle(initialHeading, heading) <= 6.0f * deltaTime + 0.0001f);
                for (int frame = 0; frame < 600 && !hasArrived; ++frame) hasArrived = BossMotion::Homing(position, heading, target, 8.0f, 6.0f, 0.05f, deltaTime);
                assert(hasArrived);
                assert(Vector3Math::Distance(position, target) == 0.0f);
                assert(BossMotion::Homing(position, heading, target, 8.0f, 6.0f, 0.05f, deltaTime));
            }
        }
    }

    Vector3 position{};
    Quaternion heading = QuaternionMath::Identity();
    assert(!BossMotion::Homing(position, heading, {1.0f, 0.0f, 0.0f}, 8.0f, 6.0f, 0.05f, 0.0f));
    assert(Vector3Math::Length(position) == 0.0f);
    assert(BossMotion::Homing(position, heading, {0.01f, 0.0f, 0.0f}, 8.0f, 6.0f, 0.05f, 0.0f));
    assert(position.x == 0.01f);
}

int main() {
    CheckHoming();
    assert(BossMotion::GetProgress(2.0f, -1.0f) == 0.0f);
    assert(BossMotion::GetProgress(2.0f, 1.0f) == 0.5f);
    assert(BossMotion::GetProgress(2.0f, 3.0f) == 1.0f);
    assert(BossMotion::GetProgress(0.0f, 0.0f) == 1.0f);
    assert(BossMotion::GetProgress(-1.0f, 0.0f) == 1.0f);
    assert(BossMotion::GetProgress(2.0f, 1.0f, {QUAD, EASE_IN}) == 0.25f);
    assert(BossMotion::GetProgress(2.0f, 0.0f, {EXPO, EASE_IN}) == 0.0f);
    assert(BossMotion::GetProgress(2.0f, 2.0f, {EXPO, EASE_OUT}) == 1.0f);

    assert(BossMotion::Lerp(2.0f, 10.0f, 2.0f, 1.0f) == 6.0f);
    assert(BossMotion::Lerp(2.0f, 10.0f, 2.0f, 1.0f, {QUAD, EASE_IN}) == 4.0f);
    const Vector3 position = BossMotion::Lerp(Vector3{2.0f, 4.0f, 6.0f}, Vector3{10.0f, 12.0f, 14.0f}, 2.0f, 1.0f, {QUAD, EASE_IN});
    assert(position.x == 4.0f && position.y == 6.0f && position.z == 8.0f);

    const Quaternion start = QuaternionMath::Identity();
    const Quaternion target = QuaternionMath::RotateZ(1.0f);
    const Quaternion rotation = BossMotion::Slerp(start, target, 2.0f, 1.0f, {QUAD, EASE_IN});
    const Vector3 direction = QuaternionMath::RotateVector(rotation, {1.0f, 0.0f, 0.0f});
    assert(std::abs(direction.x - std::cos(0.25f)) < 0.0001f);
    assert(std::abs(direction.y - std::sin(0.25f)) < 0.0001f);
    assert(std::abs(QuaternionMath::Dot(BossMotion::Slerp(start, target, 0.0f, 0.0f), target) - 1.0f) < 0.0001f);
    std::cout << "Boss motion helper checks passed.\n";
}
