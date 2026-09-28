#pragma once
#include <memory>
#include "Engine/Core/Scene/BaseScene/BaseScene.h"

namespace NemoEngine {

class SceneManager {
public:
    ~SceneManager();

    void Update();
    void Draw();
    void ChangeScene(std::unique_ptr<BaseScene> scene);
    void ApplySceneChange();
private:
    std::unique_ptr<BaseScene> currentScene_;
    std::unique_ptr<BaseScene> nextScene_;
};

} // namespace NemoEngine
