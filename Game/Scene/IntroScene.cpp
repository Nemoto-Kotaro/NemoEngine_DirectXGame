#include "IntroScene.h"
#include "GameScene.h"
#include "Engine/NemoEngine.h"

void IntroScene::Initialize() {
	// TODO: ボスとカメラを配置し、登場演出を作る。
	elapsedTime_ = 0.0f;
}

void IntroScene::Update() {
	elapsedTime_ += NemoEngine::GetDeltaTime();

	// 仮の導入時間。Enterでスキップもできる。
	if (elapsedTime_ >= kDuration || NemoEngine::IsKeyTrigger(DIK_RETURN)) {
		NemoEngine::ChangeScene(std::make_unique<GameScene>());
	}
}

void IntroScene::Draw() {
#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: IntroScene");
	ImGui::Text("Enter: Skip / Auto start after %.1f sec", kDuration);
	ImGui::End();
#endif
}
