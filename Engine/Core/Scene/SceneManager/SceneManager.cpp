#include "SceneManager.h"

namespace NemoEngine {

SceneManager::~SceneManager() = default;


void SceneManager::Update() {
    ApplySceneChange();

    if (currentScene_) {
        currentScene_->SceneUpdate();
    }
}

void SceneManager::Draw() {
    if (currentScene_) {
        currentScene_->SceneDraw();
    }
}

void SceneManager::ChangeScene(std::unique_ptr<BaseScene> scene) {
    nextScene_ = std::move(scene);
}

void SceneManager::ApplySceneChange() {
    if (nextScene_) {
        currentScene_ = std::move(nextScene_);
        currentScene_->SceneInitialize();
    }
}

} // namespace NemoEngine