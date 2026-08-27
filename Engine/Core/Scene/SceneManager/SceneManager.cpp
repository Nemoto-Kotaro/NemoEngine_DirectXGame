#include "SceneManager.h"
#include "Engine/EngineCore.h"
#include "Engine/NemoEngine.h"

namespace NemoEngine {

SceneManager::~SceneManager() = default;


void SceneManager::Update() {
    // 起動直後は切り替え元がないため、最初のSceneを作ってフェードインだけ行う。
    if (!currentScene_ && nextScene_) {
        ApplySceneChange();
        fadeInOut_.StartFadeIn(nextFadeSetting_);
    }

    fadeInOut_.Update();

    if (fadeInOut_.IsFadeOut() && fadeInOut_.IsFinished()) {
        ApplySceneChange();
        fadeInOut_.StartFadeIn();
    } else if (fadeInOut_.IsFadeIn() && fadeInOut_.IsFinished()) {
        fadeInOut_.Finish();
    }

    if (fadeInOut_.ShouldPauseCurrentScene() || fadeInOut_.ShouldPauseNextScene()) {
        return;
    }

    if (currentScene_) {
        currentScene_->SceneUpdate();
    }

    // Scene側でChangeSceneが呼ばれたフレームの描画を残してから、次フレームよりフェードアウトする。
    if (nextScene_ && !fadeInOut_.IsActive()) {
        fadeInOut_.StartFadeOut(nextFadeSetting_);
    }
}

void SceneManager::Draw() {
    if (currentScene_) {
        currentScene_->SceneDraw();
    }
    fadeInOut_.Draw();
}

void SceneManager::ChangeScene(std::unique_ptr<BaseScene> scene, const FadeInOutSetting& fadeSetting) {
    nextScene_ = std::move(scene);
    nextFadeSetting_ = fadeSetting;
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
