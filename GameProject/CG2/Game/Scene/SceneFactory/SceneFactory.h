#pragma once
#include <NemoEngine/Scene/SceneFactory/AbstractSceneFactory.h>

class SceneFactory final : public NemoEngine::AbstractSceneFactory {
public:
    std::unique_ptr<NemoEngine::BaseScene> CreateScene(const std::string& sceneName) override;
};

