#include "SceneManager.h"
#include "Core/EngineCore/EngineCore.h"
#include <NemoEngine/Core/Logger/Logger.h>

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

bool SceneManager::RegisterScene(const std::string& name, std::unique_ptr<BaseScene> (*create)()) {
    if (name.empty() || !create) {
        Logger::Log("Scene registration needs a name and a creator\n");
        return false;
    }

    if (!sceneCreators_.emplace(name, create).second) {
        Logger::Log("Scene already registered: " + name + "\n");
        return false;
    }

    return true;
}

bool SceneManager::ChangeScene(const std::string& name) {
    const std::unordered_map<std::string, std::unique_ptr<BaseScene> (*)()>::const_iterator entry = sceneCreators_.find(name);
    if (entry == sceneCreators_.end()) {
        Logger::Log("Scene not registered: " + name + "\n");
        return false;
    }

    std::unique_ptr<BaseScene> scene = entry->second();
    if (!scene) {
        Logger::Log("Scene creator returned no scene: " + name + "\n");
        return false;
    }

    nextScene_ = std::move(scene);
    return true;
}

void SceneManager::ApplySceneChange() {
    if (nextScene_) {
        currentScene_ = std::move(nextScene_);
        currentScene_->SceneInitialize();
		// シーンの読み込み時間をフェードインの経過時間へ含めない。
		EngineCore::GetTimeManger()->ResetFrameTime();
    }
}

} // namespace NemoEngine
