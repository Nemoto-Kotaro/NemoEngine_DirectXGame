#include "Game/System/BossMotion.h"
#include <NemoEngine/Core/Logger/Logger.h>
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <numbers>

using namespace NemoEngine;
void NemoEngine::Logger::Log(const std::string& message) { std::cerr << message; }

namespace {
    bool Near(float a, float b) { return std::abs(a - b) < 0.0001f; }
    void Check(const Vector3& a, const Vector3& b) { assert(Near(a.x, b.x) && Near(a.y, b.y) && Near(a.z, b.z)); }
    void Check(const Transform& a, const Transform& b) {
        Check(a.translate, b.translate);
        Check(a.scale, b.scale);
        assert(std::abs(QuaternionMath::Dot(a.rotation, b.rotation)) > 0.9999f);
    }
}

int main(int argc, char** argv) {
    assert(argc == 3);
    const auto resources = std::filesystem::path(argv[1]);
    const auto temporary = std::filesystem::path(argv[2]);
    assert(std::filesystem::equivalent(BossMotionIO::Directory(), resources));
    BossSettings settings;
    BossMotion home;
    assert(BossMotionIO::LoadSettings(resources / "settings.json", settings));
    assert(BossMotionIO::LoadMotion(resources / "motions/return.json", home));
    for (const auto& action : settings.actions) for (const auto& name : action.motions) {
        BossMotion actionMotion;
        assert(BossMotionIO::LoadMotion(resources / "motions" / (name + ".json"), actionMotion));
    }
    assert(home.boxes.size() == 8);
    assert(!BossMotionIO::IsValidName("../outside"));
    assert(!BossMotionIO::IsValidName(""));
    assert(BossMotionIO::IsValidName("return_02"));
    assert(BossMotionIO::SaveMotion(temporary / "roundtrip.json", home));
    assert(BossMotionIO::SaveMotion(temporary / "roundtrip.json", home));
    BossMotion isLoaded;
    assert(BossMotionIO::LoadMotion(temporary / "roundtrip.json", isLoaded));
    Check(isLoaded.boxes[7].target.position, home.boxes[7].target.position);
    assert(BossMotionIO::SaveSettings(temporary / "settings.json", settings));
    BossSettings roundtrip;
    assert(BossMotionIO::LoadSettings(temporary / "settings.json", roundtrip));
    assert(roundtrip.actions[0].motions == settings.actions[0].motions);

    BossBasePose start;
    start.boss.translate = {3, 4, 5};
    start.boss.scale = {2, 2, 2};
    start.boss.rotation = QuaternionMath::RotateZ(std::numbers::pi_v<float> * 0.5f);
    start.boxes[0].translate = {1, 0, 0};
    BossMotion motion = home;
    motion.motionTime = 2;
    motion.isSmooth = false;
    motion.boss.target.position = {13, 4, 5};
    motion.boss.target.scale = {2, 2, 2};
    motion.boxes[0].isParented = false;
    motion.boxes[0].target.position = {9, 10, 5};
    motion.boxes[0].wave.isEnabled = true;
    motion.boxes[0].wave.amplitude = {1, 2, 0};
    motion.boxes[0].wave.frequency = {0.25f, 0.25f, 0};
    BossMotionPlayer player;
    player.Start(motion, start);
    const auto detached = player.Sample(0);
    Check(detached.boss, start.boss);
    Check(detached.boxes[0], start.boss * start.boxes[0]);
    auto halfway = player.Update(1);
    Check(halfway.boss.translate, {8, 4, 5});
    Check(halfway.boxes[0].translate, {6, 8, 5});
    Check(player.PositionOffset(motion.boxes[0]), {1, 2, 0});
    Check(player.Sample(1).boxes[0], halfway.boxes[0]);
    assert(!player.IsFinished());
    auto end = player.Update(50);
    assert(player.IsFinished() && Near(player.GetMotionTimer(), 2));
    Check(end.boxes[0].translate, motion.boxes[0].target.position);
    assert(!end.isParented[0]);

    // 同じ帰還JSONを異なる現在値から使い、接続時にもワールド姿勢を維持する。
    player.Start(home, end);
    auto reattached = player.Sample(0);
    Check(reattached.boss * reattached.boxes[0], end.boxes[0]);
    auto returned = player.Update(home.motionTime);
    Check(returned.boxes[0], BossMotionPlayer::ToTransform(home.boxes[0].target));
    end.boxes[0].translate = {-20, 8, 1};
    player.Start(home, end);
    Check(player.Update(home.motionTime).boxes[0], returned.boxes[0]);

    std::ofstream(temporary / "invalid.json") << "{ broken json";
    assert(!BossMotionIO::LoadMotion(temporary / "invalid.json", isLoaded));
    std::ofstream(temporary / "invalid.json") << "{\"motionTime\": 0, \"isSmooth\": true}";
    assert(!BossMotionIO::LoadMotion(temporary / "invalid.json", isLoaded));
    Check(isLoaded.boxes[7].target.position, home.boxes[7].target.position);
    std::cout << "Boss motion checks passed.\n";
}
