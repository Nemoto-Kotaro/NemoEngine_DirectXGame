#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <NemoEngine/Scene/BaseScene/BaseScene.h>

namespace NemoEngine {

class SceneManager {
public:
    ~SceneManager();

    void Update();
    void Draw();
    bool RegisterScene(const std::string& name, std::unique_ptr<BaseScene> (*create)());
    bool ChangeScene(const std::string& name);
    void ApplySceneChange();
private:
    std::unordered_map<std::string, std::unique_ptr<BaseScene> (*)()> sceneCreators_;
    std::unique_ptr<BaseScene> currentScene_;
    std::unique_ptr<BaseScene> nextScene_;
};

} // namespace NemoEngine
