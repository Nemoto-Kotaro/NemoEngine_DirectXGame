#pragma once
#include <memory>
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Game/System/FadeInOut/FadeInOut.h"

namespace NemoEngine {

class SceneManager {
public:
    ~SceneManager();

    void Update();
    void Draw();
    void ChangeScene(std::unique_ptr<BaseScene> scene, const FadeInOutSetting& fadeSetting = {});
    void ApplySceneChange();
private:
    std::unique_ptr<BaseScene> currentScene_;
    std::unique_ptr<BaseScene> nextScene_;
    FadeInOutSetting nextFadeSetting_{};
    FadeInOut fadeInOut_;
};

} // namespace NemoEngine
