#include "GameEnvironment.h"
#include "Game/Camera/CameraArea.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <numbers>
#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

void GameEnvironment::Initialize(float groundY) {
    assets_.clear();
    instances_.clear();
    groundY_ = groundY;
    titleWaveTimer_ = 0.0f;
    auto variables = GetGlobalVariables();
    variables->CreateGroup("Environment");
    variables->AddItem("Environment", "blockFloorMultiplier", blockFloorMultiplier_);
    variables->ApplyValue("Environment", "blockFloorMultiplier", blockFloorMultiplier_);
    variables->AddItem("Environment", "blockFloorDepth", blockFloorDepth_);
    variables->ApplyValue("Environment", "blockFloorDepth", blockFloorDepth_);
    variables->AddItem("Environment", "backgroundHeightOffset", backgroundHeightOffset_);
    variables->ApplyValue("Environment", "backgroundHeightOffset", backgroundHeightOffset_);
    variables->AddItem("Environment", "groundPlaneHeight", groundPlaneHeight_);
    variables->ApplyValue("Environment", "groundPlaneHeight", groundPlaneHeight_);
    blockFloorMultiplier_ = (std::max)(blockFloorMultiplier_, .1f);
    const std::array<const char*, 10> assetNames = {"Pillar", "PillarMiddle", "PillarFar", "Backdrop", "RearPlatform", "Staircase", "TileBlock", "WallPanel", "Monolith", "EnergyLine"};
    const std::array<Vector3, 10> centers = {Vector3{0, 11.5f, 0}, Vector3{0, 11.5f, 0}, Vector3{0, 11.5f, 0}, Vector3{}, Vector3{0, 1.5f, 0}, Vector3{0, .5f, 2}, Vector3{}, Vector3{0, 5, .4f}, Vector3{0, .5f, 0}, Vector3{0, .5f, 0}};
    const std::array<float, 10> radii = {12.0f, 12.0f, 12.0f, .87f, 5.0f, 6.9f, 1.74f, 6.5f, .87f, .87f};
    for (size_t i = 0; i < assetNames.size(); ++i) {
        std::string directory = "resources/Models/AncientChamber_v1/";
        if (i == 6) {
            directory = "resources/Models/TileBlock/";
        }

        Model model = ModelLoad(directory + assetNames[i] + ".obj");
        for (size_t mesh = 0; mesh < model.GetSubMeshCount(); ++mesh) {
            // 遺跡は素材の明暗を使い、既存のTileBlockだけ通常の照明を使う。
            model.GetMaterial(mesh).enableLighting = i == 6;
        }

        assets_.push_back({std::move(model), centers[i], radii[i]});
    }

    Model title = CreatePrimitiveModel(PrimitiveType::Quad);
    title.SetTextureForAllSubMeshes(TextureLoad("resources/Textures/UI/Title.png"));
    title.GetMaterial(0).enableLighting = false;
    title.GetMaterial(0).alphaMode = AlphaMode::kBlend;
    const size_t titleAssetIndex = assets_.size();
    assets_.push_back({std::move(title), {}, 0.71f});

    Model groundPlane = ModelLoad("resources/Models/AncientChamber_v1/GroundPlane.obj");
    const size_t groundPlaneAssetIndex = assets_.size();
    assets_.push_back({std::move(groundPlane), {}, 354.0f});

    auto add = [&](const std::string& name, size_t asset, Vector3 position, Vector3 scale) {
        Transform transform;
        transform.translate = position + Vector3{6.0f, groundY, 0.0f};
        transform.scale = scale;
        instances_.push_back({name, asset, transform});
    };

    add("Backdrop", 3, {0, 35, 100}, {260, 120, 1});
    const std::array<Vector3, 6> farPillars = {Vector3{-40, 44, 65}, Vector3{-27, 39, 56}, Vector3{-15, 29, 62}, Vector3{13, 32, 57}, Vector3{26, 43, 64}, Vector3{41, 46, 60}};
    for (size_t i = 0; i < farPillars.size(); ++i) {
        const Vector3& value = farPillars[i];
        add("Far Pillar " + std::to_string(i + 1), 2, {value.x, 0, value.z}, {1.5f, value.y / 23.0f, 1.35f});
    }

    const std::array<Vector3, 4> middlePillars = {Vector3{-22, 35, 30}, Vector3{-10, 27, 35}, Vector3{9, 25, 34}, Vector3{21, 36, 29}};
    for (size_t i = 0; i < middlePillars.size(); ++i) {
        const Vector3& value = middlePillars[i];
        add("Middle Pillar " + std::to_string(i + 1), 1, {value.x, 0, value.z}, {1.1f, value.y / 23.0f, 1.15f});
    }

    add("Near Pillar Left", 0, {-15, 0, 12}, {1.33f, 32.0f / 23.0f, 1.33f});
    add("Near Pillar Right", 0, {15, 0, 12}, {1.33f, 32.0f / 23.0f, 1.33f});
    add("Central Monolith", 8, {0, 0, 48}, {5, 48, 4});
    add("Central Energy Line", 9, {0, 7.5f, 45.97f}, {.045f, 29, .025f});
    add("Rear Platform Left", 4, {-10, 0, 21}, {1, 1, 1});
    add("Rear Platform Right", 4, {10, 0, 21}, {1, 1, 1});
    add("Central Stairs", 5, {0, 0, 22}, {1, 1, 1});
    add("Wall Left", 7, {-24, 0, 18}, {1, 2, 1});
    add("Wall Right", 7, {24, 0, 18}, {1, 2, 1});
    for (int column = -32; column <= 12; ++column) {
        const float halfSize = blockFloorMultiplier_ * .5f;
        add("Block Floor " + std::to_string(column), 6, {static_cast<float>(column) * blockFloorMultiplier_, -halfSize, blockFloorDepth_}, {halfSize, halfSize, halfSize});
    }

    Vector3 startPosition{-8.0f, 1.0f, 0.0f};
    variables->ApplyValue("Game Start", "playerPosition", startPosition);
    add("Title", titleAssetIndex, startPosition + Vector3{3.0f, 3.0f, 3.0f} - Vector3{6.0f, groundY, 0.0f}, {10.0f, 3.5f, 1.0f});
    instances_.push_back({"Ground Plane", groundPlaneAssetIndex, {}});

    for (Instance& instance : instances_) {
        Vector3 rotation{};
        int32_t visible = 1;
        variables->AddItem("Environment", instance.name + ".position", instance.transform.translate);
        variables->AddItem("Environment", instance.name + ".rotation", rotation);
        variables->AddItem("Environment", instance.name + ".scale", instance.transform.scale);
        variables->AddItem("Environment", instance.name + ".visible", visible);
        variables->ApplyValue("Environment", instance.name + ".position", instance.transform.translate);
        variables->ApplyValue("Environment", instance.name + ".rotation", rotation);
        variables->ApplyValue("Environment", instance.name + ".scale", instance.transform.scale);
        variables->ApplyValue("Environment", instance.name + ".visible", visible);
        instance.transform.scale.x = (std::max)(instance.transform.scale.x, .001f);
        instance.transform.scale.y = (std::max)(instance.transform.scale.y, .001f);
        instance.transform.scale.z = (std::max)(instance.transform.scale.z, .001f);
        instance.transform.rotation = QuaternionMath::FromEuler(rotation * std::numbers::pi_v<float>);
        instance.isVisible = visible != 0;
    }
}

void GameEnvironment::Update() {
    titleWaveTimer_ += GetDeltaTime();
    auto variables = GetGlobalVariables();
    variables->ApplyValue("Environment", "backgroundHeightOffset", backgroundHeightOffset_);
    variables->ApplyValue("Environment", "groundPlaneHeight", groundPlaneHeight_);
#ifdef USE_IMGUI
    if (ImGui::Begin("Environment")) {
        if (ImGui::DragFloat("Background Height Offset", &backgroundHeightOffset_, .1f)) {
            variables->SetValue("Environment", "backgroundHeightOffset", backgroundHeightOffset_);
        }

        if (ImGui::DragFloat("Ground Plane Height", &groundPlaneHeight_, .1f)) {
            variables->SetValue("Environment", "groundPlaneHeight", groundPlaneHeight_);
        }

        const float previousMultiplier = blockFloorMultiplier_;
        if (ImGui::DragFloat("Block Floor Multiplier", &blockFloorMultiplier_, .1f, .1f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
            const float ratio = blockFloorMultiplier_ / previousMultiplier;
            const Vector3 origin{6.0f, groundY_, blockFloorDepth_};
            for (Instance& instance : instances_) {
                if (instance.assetIndex != 6) {
                    continue;
                }

                instance.transform.translate = origin + (instance.transform.translate - origin) * ratio;
                instance.transform.scale *= ratio;
                variables->SetValue("Environment", instance.name + ".position", instance.transform.translate);
                variables->SetValue("Environment", instance.name + ".scale", instance.transform.scale);
            }

            variables->SetValue("Environment", "blockFloorMultiplier", blockFloorMultiplier_);
        }

        const float previousDepth = blockFloorDepth_;
        if (ImGui::DragFloat("Block Floor Depth (Z)", &blockFloorDepth_, .1f)) {
            const float offset = blockFloorDepth_ - previousDepth;
            for (Instance& instance : instances_) {
                if (instance.assetIndex != 6) {
                    continue;
                }

                instance.transform.translate.z += offset;
                variables->SetValue("Environment", instance.name + ".position", instance.transform.translate);
            }

            variables->SetValue("Environment", "blockFloorDepth", blockFloorDepth_);
        }

        ImGui::TextWrapped("Select an individual model. Rotation: 1 = 180 degrees. Floor edits affect visuals only.");
        if (ImGui::BeginListBox("Models", {-1, 180})) {
            for (size_t i = 0; i < instances_.size(); ++i) {
                if (ImGui::Selectable(instances_[i].name.c_str(), selectedIndex_ == static_cast<int>(i))) {
                    selectedIndex_ = static_cast<int>(i);
                }

            }

            ImGui::EndListBox();
        }

        Instance& instance = instances_[static_cast<size_t>(selectedIndex_)];
        Vector3 rotation = QuaternionMath::ToEuler(instance.transform.rotation) / std::numbers::pi_v<float>;
        bool changed = ImGui::Checkbox("Visible", &instance.isVisible);
        changed |= ImGui::DragFloat3("Position", &instance.transform.translate.x, .1f);
        if (ImGui::DragFloat3("Rotation (x PI)", &rotation.x, .01f)) {
            instance.transform.rotation = QuaternionMath::FromEuler(rotation * std::numbers::pi_v<float>);
            changed = true;
        }

        changed |= ImGui::DragFloat3("Scale", &instance.transform.scale.x, .01f, .001f, 1000.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        if (changed) {
            variables->SetValue("Environment", instance.name + ".position", instance.transform.translate);
            variables->SetValue("Environment", instance.name + ".rotation", rotation);
            variables->SetValue("Environment", instance.name + ".scale", instance.transform.scale);
            variables->SetValue("Environment", instance.name + ".visible", static_cast<int32_t>(instance.isVisible));
        }

        if (ImGui::Button("Save Environment")) {
            variables->SaveFile("Environment");
        }

    }

    ImGui::End();
#endif
}

void GameEnvironment::Draw(const Camera& camera) {
    CameraArea view;
    if (!view.Update(camera, camera.GetTransform().translate.z + 1.0f)) {
        return;
    }

    for (const Instance& instance : instances_) {
        if (!instance.isVisible) {
            continue;
        }

        Asset& asset = assets_[instance.assetIndex];
        Transform transform = instance.transform;
        if (instance.name == "Title") {
            transform.translate.y += std::sin(titleWaveTimer_ * std::numbers::pi_v<float> * 0.5f) * 0.08f;
        } else if (instance.name == "Ground Plane") {
            transform.translate.y += groundPlaneHeight_;
        } else if (instance.assetIndex != 6) {
            transform.translate.y += backgroundHeightOffset_;
        }

        const Vector3 center = transform.translate + QuaternionMath::RotateVector(transform.rotation, asset.boundsCenter * transform.scale);
        const float radius = asset.boundsRadius * (std::max)({transform.scale.x, transform.scale.y, transform.scale.z});
        bool isOutside = false;
        for (const Vector3& normal : view.normals) {
            if (Vector3Math::Dot(normal, center - view.origin) < -radius) {
                isOutside = true;
                break;
            }

        }

        if (!isOutside) {
            DrawModel(asset.model, transform);
        }

    }
}
