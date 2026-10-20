#include "TitleScene.h"
#include "GameScene.h"
#include <NemoEngine/Core/Utility/Easing/Easing.h>
#include <cmath>
using namespace NemoEngine;
void TitleScene::Initialize() {
    Transform camera;
    camera.translate = {0, 0, -7};
    defaultCamera_.SetTransform(camera);
    const Vector2 resolution = GetResolution();
    defaultCamera_.SetPerspective(0.45f, resolution.x / resolution.y, 0.1f, 100.0f);
    defaultCamera_.UpdateMatrix();
    playerModel_ = ModelLoad("resources/Player/Player.obj");
    titleModel_ = ModelLoad("resources/TitleFont/titleFont.obj");
    playerTransform_.translate = {0, -1.2f, 0};
    playerTransform_.rotation = QuaternionMath::RotateY(6.0f);
    titleTransform_.translate = {0, 1, 0};
    fade_.Initialize();
    fade_.Start(Fade::Status::FadeIn, 2);
}
void TitleScene::Update() {
    if (phase_ == Phase::FadeIn && fade_.IsFinished()) { phase_ = Phase::Main; }
    if (phase_ == Phase::Main && IsKeyTrigger(DIK_SPACE)) {
        phase_ = Phase::FadeOut;
        fade_.Start(Fade::Status::FadeOut, 2);
    }
    if (phase_ == Phase::FadeOut && fade_.IsFinished()) { ChangeScene(std::make_unique<GameScene>()); }
    fade_.Update();
    swayTimer_ += GetDeltaTime();
    float t = std::fmod(swayTimer_, 2.0f);
    if (t > 1) { t = 2 - t; }
    titleTransform_.translate.y = std::lerp(1.1f, 1.3f, Ease::InQuad(t));
}
void TitleScene::Draw() {
    playerModel_.Draw(playerTransform_);
    titleModel_.Draw(titleTransform_);
    if (phase_ != Phase::Main) { fade_.Draw(); }
}
