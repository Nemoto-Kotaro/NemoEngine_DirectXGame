#include "Scene/SceneManager/SceneManager.h"
#include "Core/Clock/Clock.h"
#include <NemoEngine/Core/Logger/Logger.h>
#include <cassert>

// 登録と遷移予約だけを検証するため、エンジン側の実行処理はリンクしない。
void NemoEngine::Logger::Log(const std::string&) {}
void NemoEngine::Camera::Initialize(float, float) {}
void NemoEngine::Camera::UpdateMatrix() {}
void NemoEngine::Camera::UpdateShake() {}
NemoEngine::Quaternion NemoEngine::QuaternionMath::Identity() { return {0, 0, 0, 1}; }
NemoEngine::Vector3 NemoEngine::QuaternionMath::ToEuler(const Quaternion&) { return {}; }
void NemoEngine::BaseScene::SceneInitialize() {}
void NemoEngine::BaseScene::SceneUpdate() {}
void NemoEngine::BaseScene::SceneDraw() {}
void NemoEngine::Clock::ResetFrameTime() {}

namespace {
int created = 0;
int destroyed = 0;

class TestScene : public NemoEngine::BaseScene {
public:
    TestScene() { ++created; }
    ~TestScene() override { ++destroyed; }

private:
    void Initialize() override {}
    void Update() override {}
    void Draw() override {}
};
}

int main() {
    NemoEngine::SceneManager manager;
    assert(manager.RegisterScene("Game", []() -> std::unique_ptr<NemoEngine::BaseScene> {
        return std::make_unique<TestScene>();
    }));
    const auto emptyCreator = []() -> std::unique_ptr<NemoEngine::BaseScene> { return {}; };
    assert(!manager.RegisterScene("Game", emptyCreator));
    assert(manager.RegisterScene("Empty", emptyCreator));
    assert(created == 0);

    assert(manager.ChangeScene("Game"));
    assert(created == 1);
    assert(!manager.ChangeScene("Unknown"));
    assert(!manager.ChangeScene("Empty"));
    assert(destroyed == 0);

    assert(manager.ChangeScene("Game"));
    assert(created == 2 && destroyed == 1);
}
