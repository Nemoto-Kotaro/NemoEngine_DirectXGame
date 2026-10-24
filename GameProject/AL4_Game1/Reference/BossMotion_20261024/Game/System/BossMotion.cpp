#include "BossMotion.h"
#include <NemoEngine/Core/Logger/Logger.h>
#include <json.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <numbers>
#ifdef _WIN32
#define NOMINMAX
#include <Windows.h>
#endif

using namespace NemoEngine;
using Json = nlohmann::json;

namespace {
    constexpr float kRadians = std::numbers::pi_v<float> / 180.0f;

    Json Encode(const Vector3& value) { return Json::array({value.x, value.y, value.z}); }

    bool ReadVector(const Json& data, Vector3& result) {
        if (!data.is_array() || data.size() != 3) return false;
        for (const auto& value : data) {
            if (!value.is_number() || !std::isfinite(value.get<float>())) return false;
        }
        result = {data[0].get<float>(), data[1].get<float>(), data[2].get<float>()};
        return true;
    }

    Json Encode(const BossPositionEffect& effect) {
        return {{"isEnabled", effect.isEnabled}, {"amplitude", Encode(effect.amplitude)}, {"frequency", Encode(effect.frequency)}, {"phaseDegrees", Encode(effect.phaseDegrees)}};
    }

    bool Decode(const Json& data, BossPositionEffect& effect) {
        if (!data.is_object() || !data.contains("isEnabled") || !data["isEnabled"].is_boolean()) return false;
        effect.isEnabled = data["isEnabled"].get<bool>();
        return data.contains("amplitude") && ReadVector(data["amplitude"], effect.amplitude) && data.contains("frequency") && ReadVector(data["frequency"], effect.frequency) && data.contains("phaseDegrees") && ReadVector(data["phaseDegrees"], effect.phaseDegrees);
    }

    Json Encode(const BossMotionTrack& track) {
        return {{"isEnabled", track.isEnabled}, {"position", Encode(track.target.position)}, {"rotationDegrees", Encode(track.target.rotationDegrees)}, {"scale", Encode(track.target.scale)}, {"shake", Encode(track.shake)}, {"wave", Encode(track.wave)}};
    }

    bool Decode(const Json& data, BossMotionTrack& track) {
        if (!data.is_object() || !data.contains("isEnabled") || !data["isEnabled"].is_boolean()) return false;
        track.isEnabled = data["isEnabled"].get<bool>();
        if (!data.contains("position") || !ReadVector(data["position"], track.target.position)) return false;
        if (!data.contains("rotationDegrees") || !ReadVector(data["rotationDegrees"], track.target.rotationDegrees)) return false;
        if (!data.contains("scale") || !ReadVector(data["scale"], track.target.scale)) return false;
        if (track.target.scale.x <= 0.0f || track.target.scale.y <= 0.0f || track.target.scale.z <= 0.0f) return false;
        return data.contains("shake") && Decode(data["shake"], track.shake) && data.contains("wave") && Decode(data["wave"], track.wave);
    }

    bool ReadJson(const std::filesystem::path& path, Json& data) {
        std::ifstream file(path);
        if (file) data = Json::parse(file, nullptr, false);
        if (!file || data.is_discarded() || !data.is_object()) {
            Logger::Log("Boss JSON: failed to read " + path.string() + "\n");
            return false;
        }
        return true;
    }

    bool WriteJson(const std::filesystem::path& path, const Json& data) {
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);
        if (error) { Logger::Log("Boss JSON: failed to create directory\n"); return false; }
        auto temporary = path;
        temporary += ".tmp";
        std::ofstream file(temporary);
        if (!file) { Logger::Log("Boss JSON: failed to open " + temporary.string() + "\n"); return false; }
        file << data.dump(2) << '\n';
        file.close();
        if (!file) { Logger::Log("Boss JSON: write failed " + temporary.string() + "\n"); return false; }
#ifdef _WIN32
        if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
#else
        std::filesystem::rename(temporary, path, error);
        if (error) {
#endif
            Logger::Log("Boss JSON: replace failed " + path.string() + "\n");
            return false;
        }
        return true;
    }

    Transform Interpolate(const Transform& start, const BossMotionTrack& track, float t) {
        if (!track.isEnabled) return start;
        Transform result;
        result.translate = Vector3Math::Lerp(start.translate, track.target.position, t);
        result.scale = Vector3Math::Lerp(start.scale, track.target.scale, t);
        // shortcut: 回転は最短経路の姿勢補間。周回が必要になったら回転量トラックを追加する。
        result.rotation = QuaternionMath::Slerp(start.rotation, QuaternionMath::FromEuler(track.target.rotationDegrees * kRadians), t);
        return result;
    }

    Vector3 Effect(const BossPositionEffect& effect, float seconds, bool isShake) {
        if (!effect.isEnabled) return {};
        auto axis = [seconds, isShake](float amplitude, float frequency, float phase) {
            const float angle = seconds * frequency * 2.0f * std::numbers::pi_v<float> + phase * kRadians;
            // 複数の周波数を混ぜ、乱数のフレームレート依存を避ける。
            return amplitude * (isShake ? (std::sin(angle) + 0.5f * std::sin(angle * 2.17f)) / 1.5f : std::sin(angle));
        };
        return {axis(effect.amplitude.x, effect.frequency.x, effect.phaseDegrees.x), axis(effect.amplitude.y, effect.frequency.y, effect.phaseDegrees.y), axis(effect.amplitude.z, effect.frequency.z, effect.phaseDegrees.z)};
    }
}

std::filesystem::path BossMotionIO::Directory() {
#ifdef NEMO_DEV_TOOLS
    const auto source = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path() / "resources/Boss";
    if (std::filesystem::is_directory(source)) return source;
#endif
    return "resources/Boss";
}

bool BossMotionIO::IsValidName(const std::string& name) {
    return !name.empty() && name.size() < 128 && std::all_of(name.begin(), name.end(), [](unsigned char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'; });
}

bool BossMotionIO::LoadMotion(const std::filesystem::path& path, BossMotion& motion) {
    Json data;
    BossMotion next;
    bool isValid = ReadJson(path, data) && data.contains("motionTime") && data["motionTime"].is_number() && data.contains("isSmooth") && data["isSmooth"].is_boolean();
    if (isValid) {
        next.motionTime = data["motionTime"].get<float>();
        next.isSmooth = data["isSmooth"].get<bool>();
        isValid = std::isfinite(next.motionTime) && next.motionTime > 0.0f && data.contains("boss") && Decode(data["boss"], next.boss) && data.contains("boxes") && data["boxes"].is_array() && data["boxes"].size() == kBossBoxCount;
    }
    for (size_t i = 0; isValid && i < kBossBoxCount; ++i) {
        const auto& box = data["boxes"][i];
        isValid = Decode(box, next.boxes[i]) && box.contains("isParented") && box["isParented"].is_boolean();
        if (isValid) next.boxes[i].isParented = box["isParented"].get<bool>();
    }
    if (!isValid) { Logger::Log("Boss JSON: invalid motion " + path.string() + "\n"); return false; }
    motion = next;
    return true;
}

bool BossMotionIO::SaveMotion(const std::filesystem::path& path, const BossMotion& motion) {
    Json data = {{"motionTime", motion.motionTime}, {"isSmooth", motion.isSmooth}, {"boss", Encode(motion.boss)}, {"boxes", Json::array()}};
    for (const auto& box : motion.boxes) {
        Json entry = Encode(box);
        entry["isParented"] = box.isParented;
        data["boxes"].push_back(entry);
    }
    return WriteJson(path, data);
}

bool BossMotionIO::LoadSettings(const std::filesystem::path& path, BossSettings& settings) {
    Json data;
    if (!ReadJson(path, data)) return false;
    BossSettings next;
    bool isValid = data.contains("initialMotion") && data["initialMotion"].is_string() && data.contains("rootWaitTime") && data["rootWaitTime"].is_number() && data.contains("isAutoPlay") && data["isAutoPlay"].is_boolean() && data.contains("actions") && data["actions"].is_array();
    if (isValid) {
        next.initialMotion = data["initialMotion"].get<std::string>();
        next.rootWaitTime = data["rootWaitTime"].get<float>();
        next.isAutoPlay = data["isAutoPlay"].get<bool>();
        isValid = IsValidName(next.initialMotion) && std::isfinite(next.rootWaitTime) && next.rootWaitTime >= 0.0f;
        next.actions.clear();
    }
    if (isValid) for (const auto& entry : data["actions"]) {
        if (!entry.is_object() || !entry.contains("name") || !entry["name"].is_string() || !entry.contains("motions") || !entry["motions"].is_array() || entry["motions"].size() != 3) { isValid = false; break; }
        BossAction action;
        action.name = entry["name"].get<std::string>();
        for (size_t i = 0; i < 3; ++i) {
            if (!entry["motions"][i].is_string()) { isValid = false; break; }
            action.motions[i] = entry["motions"][i].get<std::string>();
            if (!IsValidName(action.motions[i])) { isValid = false; break; }
        }
        if (!isValid) break;
        next.actions.push_back(action);
    }
    if (!isValid) { Logger::Log("Boss JSON: invalid settings " + path.string() + "\n"); return false; }
    settings = next;
    return true;
}

bool BossMotionIO::SaveSettings(const std::filesystem::path& path, const BossSettings& settings) {
    Json data = {{"initialMotion", settings.initialMotion}, {"rootWaitTime", settings.rootWaitTime}, {"isAutoPlay", settings.isAutoPlay}, {"actions", Json::array()}};
    for (const auto& action : settings.actions) data["actions"].push_back({{"name", action.name}, {"motions", action.motions}});
    return WriteJson(path, data);
}

Transform BossMotionPlayer::ToTransform(const BossMotionTransform& value) {
    Transform result;
    result.translate = value.position;
    result.rotation = QuaternionMath::FromEuler(value.rotationDegrees * kRadians);
    result.scale = value.scale;
    return result;
}

Transform BossMotionPlayer::ToLocal(const Transform& world, const Transform& parent) {
    Transform local;
    const auto inverse = QuaternionMath::Inverse(parent.rotation);
    const auto offset = QuaternionMath::RotateVector(inverse, world.translate - parent.translate);
    local.translate = {offset.x / parent.scale.x, offset.y / parent.scale.y, offset.z / parent.scale.z};
    local.scale = {world.scale.x / parent.scale.x, world.scale.y / parent.scale.y, world.scale.z / parent.scale.z};
    local.rotation = inverse * world.rotation;
    return local;
}

void BossMotionPlayer::Start(const BossMotion& motion, const BossBasePose& current) {
    motion_ = motion;
    motionStartPose_ = current;
    motionTimer_ = 0.0f;
    for (size_t i = 0; i < kBossBoxCount; ++i) {
        if (current.isParented[i] == motion.boxes[i].isParented) continue;
        motionStartPose_.boxes[i] = motion.boxes[i].isParented ? ToLocal(current.boxes[i], current.boss) : current.boss * current.boxes[i];
        motionStartPose_.isParented[i] = motion.boxes[i].isParented;
    }
}

BossBasePose BossMotionPlayer::Sample(float seconds) const {
    float t = std::clamp(seconds / motion_.motionTime, 0.0f, 1.0f);
    if (motion_.isSmooth) t = t * t * (3.0f - 2.0f * t);
    BossBasePose result = motionStartPose_;
    result.boss = Interpolate(motionStartPose_.boss, motion_.boss, t);
    for (size_t i = 0; i < kBossBoxCount; ++i) result.boxes[i] = Interpolate(motionStartPose_.boxes[i], motion_.boxes[i], t);
    return result;
}

BossBasePose BossMotionPlayer::Update(float deltaTime) {
    motionTimer_ = (std::min)(motionTimer_ + (std::max)(deltaTime, 0.0f), motion_.motionTime);
    return Sample(motionTimer_);
}

Vector3 BossMotionPlayer::PositionOffset(const BossMotionTrack& track) const {
    return Effect(track.shake, motionTimer_, true) + Effect(track.wave, motionTimer_, false);
}
