#include "ResultScene.h"
#include "GameScene.h"
#include "TitleScene.h"
#include "Engine/NemoEngine.h"

void ResultScene::Initialize() {
	const char* texturePath = result_ == BattleResult::kClear
		? "resources/Textures/clearKari.png"
		: "resources/Textures/gameOverKari.png";
	backgroundSprite_.texture_ = NemoEngine::TextureLoad(texturePath);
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
	const NemoEngine::Transform2D backgroundTransform = {
		.scale{1280.0f, 720.0f},
		.rotation{0.0f},
		.position{640.0f, 360.0f},
	};
	NemoEngine::DrawSprite(backgroundSprite_, backgroundTransform);

#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: ResultScene (%s)",
		result_ == BattleResult::kClear ? "CLEAR" : "GAME OVER");
	ImGui::Text("R: Retry / Enter: Title");
	ImGui::End();
#endif
}
