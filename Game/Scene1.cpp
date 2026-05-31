#include "Scene1.h"


void Scene1::Initialize() {

	sprite.texture_ = uvCheckerTexture;
	sprite.transform_ = { {1280.0f,720.0f},0.0f,{640.0f,360.0f} };


}


void Scene1::Update() {

#ifdef USE_IMGUI
	ImGui::ShowDemoWindow();


	ImGui::Begin("Setting");
	ImGuiUtility::EditTransform2D(sprite.transform_, "sprite");
	ImGui::Checkbox("useMonsterBall",&useMonsterBall);
	ImGui::End();
#endif // USE_IMGUI

	sprite.texture_ = useMonsterBall ? monsterBallTexture: uvCheckerTexture;
};


void Scene1::Draw() {
	//NemoEngine::Draw(sprite);

	NemoEngine::DrawTunnel(transform);
}