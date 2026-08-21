#include "TitleScene.h"
#include "GameScene.h"
#include "Engine/NemoEngine.h"

void TitleScene::Initialize() {
	backgroundSprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/titleKari.png");
}

void TitleScene::Update() {
	// 仮の開始操作。タイトルUI完成後にボタン操作へ置き換える。
	if (NemoEngine::IsKeyTrigger(DIK_RETURN)) {
		NemoEngine::ChangeScene(std::make_unique<GameScene>());
	}
}

void TitleScene::Draw() {
	const NemoEngine::Transform2D backgroundTransform = {
		.scale{1280.0f, 720.0f},
		.rotation{0.0f},
		.position{640.0f, 360.0f},
	};
	NemoEngine::DrawSprite(backgroundSprite_, backgroundTransform);

#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: TitleScene");
	ImGui::Text("Enter: Start");
	ImGui::End();
#endif
}
