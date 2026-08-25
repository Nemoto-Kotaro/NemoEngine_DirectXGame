#include "TitleScene.h"
#include "GameScene.h"
#include "Engine/NemoEngine.h"
#include <cmath>

void TitleScene::Initialize() {
	defaultCamera_.SetFarZ(500.0f);

	skyDome_ = std::make_unique<SkyDome>();
	skyDome_->Initialize();
	ground_ = std::make_unique<Ground>();
	ground_->Initialize();

	bossKomaModel_ = NemoEngine::ModelLoad("resources/Models/Boss/koma.obj");
	bossKomaHeadModel_ = NemoEngine::ModelLoad("resources/Models/Boss/komaHead.obj");
	std::map<std::string, NemoEngine::Model*> bossModels;
	bossModels["Koma"] = &bossKomaModel_;
	bossModels["KomaHead"] = &bossKomaHeadModel_;

	boss_ = std::make_unique<Boss>();
	boss_->Initialize(bossModels);
	boss_->SetStackedState();
}

void TitleScene::Update() {
	// ============================================================
	// タイトル演出の調整
	// ============================================================
#ifdef USE_IMGUI
	ImGui::Begin("Title Setting");
	ImGui::DragFloat3("Camera Target", &cameraTarget_.x, 0.1f);
	ImGui::DragFloat("Camera Orbit Speed", &cameraOrbitSpeed_, 0.01f, 0.0f, 3.0f);
	ImGui::DragFloat("Camera Orbit Angle", &cameraOrbitAngle_, 0.01f, 0.0f, 1.5f);
	ImGui::DragFloat("Camera Distance", &cameraDistance_, 0.1f, 1.0f, 50.0f);
	ImGui::DragFloat("Camera Height", &cameraHeight_, 0.1f, -10.0f, 30.0f);
	ImGui::SeparatorText("Boss Motion");
	ImGui::DragFloat3("Boss Base Position", &bossBasePosition_.x, 0.1f);
	ImGui::DragFloat("Boss Slide Speed", &bossSlideSpeed_, 0.01f, 0.0f, 5.0f);
	ImGui::DragFloat("Boss Slide Amplitude", &bossSlideAmplitude_, 0.1f, 0.0f, 10.0f);
	ImGui::DragFloat("Boss Depth Speed", &bossDepthSpeed_, 0.01f, 0.0f, 5.0f);
	ImGui::DragFloat("Boss Depth Amplitude", &bossDepthAmplitude_, 0.1f, 0.0f, 10.0f);
	ImGui::DragFloat("Boss Rotation Speed", &bossRotationSpeed_, 0.01f, 0.0f, 5.0f);
	ImGui::End();

	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: TitleScene");
	ImGui::Text("Enter: Start");
	ImGui::End();
#endif

	// ボスの周囲をゆっくり見る、タイトル用のカメラワーク。
	cameraTime_ += NemoEngine::GetDeltaTime();
	const float orbitAngle = std::sin(cameraTime_ * cameraOrbitSpeed_) * cameraOrbitAngle_;
	const NemoEngine::Vector3 cameraPosition = {
		cameraTarget_.x + std::sin(orbitAngle) * cameraDistance_,
		cameraHeight_,
		cameraTarget_.z - std::cos(orbitAngle) * cameraDistance_,
	};

	NemoEngine::Transform cameraTransform = defaultCamera_.GetTransform();
	cameraTransform.translate = cameraPosition;
	cameraTransform.rotation = NemoEngine::QuaternionMath::LookRotation(cameraTarget_ - cameraPosition, { 0.0f, 1.0f, 0.0f });
	defaultCamera_.SetTransform(cameraTransform);

	NemoEngine::Transform bossDisplayTransform = NemoEngine::Transform::Identity();
	bossDisplayTransform.translate = {
		bossBasePosition_.x + std::sin(cameraTime_ * bossSlideSpeed_) * bossSlideAmplitude_,
		bossBasePosition_.y,
		bossBasePosition_.z + std::sin(cameraTime_ * bossDepthSpeed_) * bossDepthAmplitude_,
	};
	bossDisplayTransform.rotation = NemoEngine::QuaternionMath::AxisAngle({ 0.0f, 1.0f, 0.0f }, cameraTime_ * bossRotationSpeed_);
	boss_->SetDisplayTransform(bossDisplayTransform);

	boss_->Update();

	// 仮の開始操作。タイトルUI完成後にボタン操作へ置き換える。
	if (NemoEngine::IsKeyTrigger(DIK_RETURN)) {
		NemoEngine::ChangeScene(std::make_unique<GameScene>());
	}
}

void TitleScene::Draw() {
	AxisDraw();
	skyDome_->Draw();
	ground_->Draw();
	boss_->Draw();
}
