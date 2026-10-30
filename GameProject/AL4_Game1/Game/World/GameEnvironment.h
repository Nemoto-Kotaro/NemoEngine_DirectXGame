#pragma once
#include <NemoEngine/NemoEngine.h>
#include <vector>

class GameEnvironment {
public:
    void Initialize(float groundY);
    void Update();
    void Draw(const NemoEngine::Camera& camera);

private:
    struct Asset {
        NemoEngine::Model model;
        NemoEngine::Vector3 boundsCenter;
        float boundsRadius;
    };

    struct Instance {
        std::string name;
        size_t assetIndex;
        NemoEngine::Transform transform;
        bool isVisible = true;
    };

    std::vector<Asset> assets_;
    std::vector<Instance> instances_;
    int selectedIndex_ = 0;
    float blockFloorMultiplier_ = 10.0f;
    float blockFloorDepth_ = 0.0f;
    float groundY_ = 0.5f;
    float titleWaveTimer_ = 0.0f;
    float backgroundHeightOffset_ = 0.0f;
    float groundPlaneHeight_ = 0.0f;
};
