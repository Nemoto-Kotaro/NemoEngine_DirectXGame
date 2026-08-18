#include "ResultScene.h"
#include "GameScene.h"
#include "TitleScene.h"
#include "Engine/NemoEngine.h"

void ResultScene::Initialize() {
	// TODO: result_ に応じてCLEARまたはGAME OVERのUIを準備する。
}

void ResultScene::Update() {
	// R: リトライ、Enter: タイトルへ戻る。
	if (NemoEngine::IsKeyTrigger(DIK_R)) {
		NemoEngine::ChangeScene(std::make_unique<GameScene>());
	}
	if (NemoEngine::IsKeyTrigger(DIK_RETURN)) {
		NemoEngine::ChangeScene(std::make_unique<TitleScene>());
	}
}

void ResultScene::Draw() {
#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: ResultScene (%s)",
		result_ == BattleResult::kClear ? "CLEAR" : "GAME OVER");
	ImGui::Text("R: Retry / Enter: Title");
	ImGui::End();
#endif
}
