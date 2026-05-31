#include "SceneManager.h"

SceneManager::~SceneManager() = default;


void SceneManager::Update() {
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

    currentScene_ = std::move(scene);
    currentScene_->SceneInitialize();
}