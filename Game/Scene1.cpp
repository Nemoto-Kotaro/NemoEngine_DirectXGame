#include "Scene1.h"
#include "Scene2.h"


void Scene1::Initialize() {
	triangle1.rotation = QuaternionMath::AxisAngle({ 0.0f,1.0f,0.0f }, static_cast<float>(std::numbers::pi) / 4.0f);
	triangle1.scale = { 5.0f,5.0f,5.0f };
	rotateEdit1 = QuaternionMath::ToEuler(triangle1.rotation);


	triangle1.rotation = QuaternionMath::AxisAngle({ 0.0f,-1.0f,0.0f }, static_cast<float>(std::numbers::pi) / 4.0f);
	triangle2.scale = { 5.0f,5.0f,5.0f };
	rotateEdit2 = QuaternionMath::ToEuler(triangle2.rotation);

	uvCheckerTexture = NemoEngine::TextureLoad("resources/uvChecker.png");
	monsterBallTexture = NemoEngine::TextureLoad("resources/monsterBall.png");
	treeTexture = NemoEngine::TextureLoad("resources/Tree.png");

	texture1 = uvCheckerTexture;
	texture2 = uvCheckerTexture;

}


void Scene1::Update() {

#ifdef USE_IMGUI
	ImGui::ShowDemoWindow();


	ImGui::Begin("Setting");
	if (ImGui::Button("ChangeScene")) {
		NemoEngine::ChangeScene(std::make_unique<Scene2>());
	}

	Texture textureList[] = { uvCheckerTexture,monsterBallTexture,treeTexture};
	const char* items[] = { "uvChecker", "monsterBall","tree"};
	int itemCount = sizeof(textureList) / sizeof(textureList[0]);


	if (ImGui::CollapsingHeader("triangle1")) {
		ImGuiUtility::EditTransform(triangle1, rotateEdit1, "triangle1");
		ImGui::ColorEdit4("color1", &color1.x);

		int currentItem = 0;
		for (int i = 0; i < itemCount; i++) {
			if (textureList[i].handle.ptr == texture1.handle.ptr) {
				currentItem = i;
				break;
			}
		}

		if (ImGui::Combo("texture1", &currentItem, items, IM_ARRAYSIZE(items))) {
			texture1 = textureList[currentItem];
		}
	}

	if (ImGui::CollapsingHeader("triangle2")) {
		ImGuiUtility::EditTransform(triangle2, rotateEdit2, "triangle2");
		ImGui::ColorEdit4("color2", &color2.x);

		int currentItem = 0;
		for (int i = 0; i < itemCount; i++) {
			if (textureList[i].handle.ptr == texture2.handle.ptr) {
				currentItem = i;
				break;
			}
		}

		if (ImGui::Combo("texture2", &currentItem, items, IM_ARRAYSIZE(items))) {
			texture2 = textureList[currentItem];
		}

	}

	ImGui::End();
#endif // USE_IMGUI


	if (NemoEngine::IsKeyTrigger(DIK_RETURN)) {
		NemoEngine::ChangeScene(std::make_unique<Scene2>());
	}
};


void Scene1::Draw() {
	NemoEngine::DrawTriangle(triangle1, color1, texture1, { { 1.0f, 1.0f }, 0.0f, { 0.0f, 0.0f } });
	NemoEngine::DrawTriangle(triangle2, color2, texture2, { { 1.0f, 1.0f }, 0.0f, { 0.0f, 0.0f } });
}