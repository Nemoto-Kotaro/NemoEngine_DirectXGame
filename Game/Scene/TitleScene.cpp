#include "TitleScene.h"
#include "IntroScene.h"
#include "Engine/NemoEngine.h"

void TitleScene::Initialize() {
	// TODO: タイトル用のUI・背景をここで初期化する。
}

void TitleScene::Update() {
	// 仮の開始操作。タイトルUI完成後にボタン操作へ置き換える。
	if (NemoEngine::IsKeyTrigger(DIK_RETURN)) {
		NemoEngine::ChangeScene(std::make_unique<IntroScene>());
	}
}

void TitleScene::Draw() {
#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: TitleScene");
	ImGui::Text("Enter: Start");
	ImGui::End();
#endif
}
