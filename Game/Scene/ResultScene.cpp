#include "ResultScene.h"
#include "GameScene.h"
#include "TitleScene.h"
#include "Engine/NemoEngine.h"
#include <cmath>

void ResultScene::Initialize() {
	defaultCamera_.SetFarZ(500.0f);

	skyDome_ = std::make_unique<SkyDome>();
	skyDome_->Initialize();
	ground_ = std::make_unique<Ground>();
	ground_->Initialize();

	komaModel_ = NemoEngine::ModelLoad("resources/Models/Boss/koma.obj");
	komaHeadModel_ = NemoEngine::ModelLoad("resources/Models/Boss/komaHead.obj");

	komaTransforms_[0] = { {1.0f, 1.0f, 1.0f}, NemoEngine::QuaternionMath::AxisAngle({ 0.0f, 0.0f, 1.0f }, 1.45f), { -2.2f, 0.65f, 7.3f } };
	komaTransforms_[1] = { {1.0f, 1.0f, 1.0f}, NemoEngine::QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, 1.57f), { 1.8f, 0.55f, 8.6f } };
	komaTransforms_[2] = { {1.0f, 1.0f, 1.0f}, NemoEngine::QuaternionMath::AxisAngle({ 0.0f, 0.0f, 1.0f }, -1.30f), { 0.2f, 0.7f, 10.2f } };
	headTransform_ = { {1.0f, 1.0f, 1.0f}, NemoEngine::QuaternionMath::AxisAngle({ 0.0f, 0.0f, 1.0f }, -1.42f), { 0.2f, 1.25f, 8.1f } };

	clearOverlaySprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/clearKari.png");
	clearOverlaySprite_.material_.psoName = "Transparent";
	clearOverlaySprite_.material_.color = { 1.0f, 1.0f, 1.0f, 0.78f };
}

void ResultScene::Update() {
	cameraTime_ += NemoEngine::GetDeltaTime();
	const float orbitAngle = std::sin(cameraTime_ * 0.22f) * 0.25f;
	const NemoEngine::Vector3 cameraTarget = { 0.0f, 1.6f, 8.2f };
	const NemoEngine::Vector3 cameraPosition = {
		std::sin(orbitAngle) * 12.0f,
		5.0f,
		cameraTarget.z - std::cos(orbitAngle) * 12.0f,
	};
	NemoEngine::Transform cameraTransform = defaultCamera_.GetTransform();
	cameraTransform.translate = cameraPosition;
	cameraTransform.rotation = NemoEngine::QuaternionMath::LookRotation(cameraTarget - cameraPosition, { 0.0f, 1.0f, 0.0f });
	defaultCamera_.SetTransform(cameraTransform);

	//=============クリア後の画面遷移入力=============
	const bool isRetryTriggered = NemoEngine::IsKeyTrigger(DIK_R) || NemoEngine::IsPadTrigger(NemoEngine::PadButton::A) || NemoEngine::IsPadTrigger(NemoEngine::PadButton::X);
	if (isRetryTriggered) {
		NemoEngine::ChangeScene(std::make_unique<GameScene>());
	}

	const bool isTitleTriggered = NemoEngine::IsKeyTrigger(DIK_RETURN) || NemoEngine::IsKeyTrigger(DIK_ESCAPE) || NemoEngine::IsPadTrigger(NemoEngine::PadButton::B);
	if (isTitleTriggered) {
		NemoEngine::ChangeScene(std::make_unique<TitleScene>());
	}

#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: ClearScene");
	ImGui::Text("R / Pad A or X: Retry");
	ImGui::Text("Enter / Esc / Pad B: Title");
	ImGui::End();
#endif
}

void ResultScene::Draw() {
	skyDome_->Draw();
	ground_->Draw();
	for (const NemoEngine::Transform& transform : komaTransforms_) {
		NemoEngine::DrawModel(komaModel_, transform);
	}

	NemoEngine::DrawModel(komaHeadModel_, headTransform_);

	const NemoEngine::Transform2D overlayTransform = {
		.scale{1280.0f, 720.0f},
		.rotation{0.0f},
		.position{640.0f, 360.0f},
	};
	NemoEngine::DrawSprite(clearOverlaySprite_, overlayTransform);
}
