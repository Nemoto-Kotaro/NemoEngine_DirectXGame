#include "GameSound.h"
#include <NemoEngine/Core/Logger/Logger.h>
#include <algorithm>
#include <filesystem>
#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

std::array<GameSound::Entry, static_cast<size_t>(GameSound::Id::kCount)> GameSound::sounds_ = {{
    {"Tutorial BGM", "resources/Sound/tutorialBGM.mp3"},
    {"Boss BGM Intro", "resources/Sound/BossBGM/pre.mp3"},
    {"Boss BGM Loop", "resources/Sound/BossBGM/loop.mp3"},
    {"Charge", "resources/Sound/Charge.mp3"},
    {"Shot", "resources/Sound/shot.mp3"},
    {"Charge Shot", "resources/Sound/ChargeShot.mp3"},
    {"Jump", "resources/Sound/PlayerJump.mp3"},
    {"Slash", "resources/Sound/Slash.mp3"},
    {"Boss Shot", "resources/Sound/BossShot.mp3"},
    {"Ground Impact", "resources/Sound/Gan.mp3"},
    {"Rush", "resources/Sound/Rush.mp3"},
    {"Boss Move", "resources/Sound/bossMove.mp3"},
    {"Hit", "resources/Sound/BossDamageShot.mp3"},
    {"Charged Hit", "resources/Sound/BossDamageChagerShot.mp3"},
    {"Player Damage", "resources/Sound/PlayerDamage.mp3"},
    {"Clear Fanfare", "resources/Sound/ClearFanfare.mp3"},
}};

void GameSound::Initialize() {
    StopAll();
    auto* variables = GetGlobalVariables();
    variables->CreateGroup("Sound");
    for (auto& entry : sounds_) {
        variables->AddItem("Sound", entry.name, entry.volume);
        variables->ApplyValue("Sound", entry.name, entry.volume);
        entry.volume = std::clamp(entry.volume, 0.0f, 1.0f);
        entry.sound = nullptr;
        if (std::filesystem::exists(entry.path)) {
            entry.sound = &SoundLoad(entry.path);
        } else {
            Logger::Log(std::string("GameSound: missing ") + entry.path + "\n");
        }

    }

}

void GameSound::Update() {
    auto* variables = GetGlobalVariables();
    for (auto& entry : sounds_) {
        variables->ApplyValue("Sound", entry.name, entry.volume);
        entry.volume = std::clamp(entry.volume, 0.0f, 1.0f);
        std::erase_if(entry.voices, [](const SoundInstance& voice) { return !voice.IsPlaying(); });
        for (auto& voice : entry.voices) {
            voice.SetVolume(entry.volume);
        }

    }

    if (bgm_ == Id::kBossPre && sounds_[static_cast<size_t>(bgm_)].voices.empty()) {
        StartBgm(Id::kBossLoop);
    }

}

void GameSound::Play(Id id, bool loop) {
    auto& entry = sounds_[static_cast<size_t>(id)];
    if (entry.sound) {
        entry.voices.push_back(SoundPlay(*entry.sound, entry.volume, loop));
    }

}

void GameSound::Stop(Id id) {
    auto& entry = sounds_[static_cast<size_t>(id)];
    for (auto& voice : entry.voices) {
        voice.Stop();
    }

    entry.voices.clear();
}

void GameSound::StopAll() {
    for (size_t i = 0; i < sounds_.size(); ++i) {
        Stop(static_cast<Id>(i));
    }

    bgm_ = Id::kCount;
}

void GameSound::StartBgm(Id id) {
    if (bgm_ != Id::kCount) {
        Stop(bgm_);
    }

    bgm_ = id;
    Play(id, id != Id::kBossPre);
}

void GameSound::DebugImGui() {
#ifdef USE_IMGUI
    if (ImGui::Begin("Sound")) {
        auto* variables = GetGlobalVariables();
        for (auto& entry : sounds_) {
            if (ImGui::SliderFloat(entry.name, &entry.volume, 0.0f, 1.0f, "%.2f")) {
                variables->SetValue("Sound", entry.name, entry.volume);
                for (auto& voice : entry.voices) {
                    voice.SetVolume(entry.volume);
                }

            }

            if (!entry.sound) {
                ImGui::SameLine();
                ImGui::TextUnformatted("(missing)");
            }

        }

        if (ImGui::Button("Save Sound")) {
            variables->SaveFile("Sound");
        }

    }

    ImGui::End();
#endif
}
