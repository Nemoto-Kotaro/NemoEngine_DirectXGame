#include "ResultScene.h"
#include "GameScene.h"
#include "TitleScene.h"
#include "Game/Initialize/InitializeGame.h"
#include "Engine/NemoEngine.h"
#include "Engine/Utility/Easing/Easing.h"
#include <algorithm>
#include <cmath>

ResultScene::~ResultScene() {
	if (bgmInstance_) {
		bgmInstance_->Stop();
	}

}

void ResultScene::Initialize() {
	RegisterGlobalVariables();
	ApplyGlobalVariables();
	bgm_ = &LoadGameSound("resources/Sounds/ClaerBGM.mp3");
	clearSe_ = &LoadGameSound("resources/Sounds/Clear.mp3");
	enterSe_ = &LoadGameSound("resources/Sounds/Enter.mp3");
	backTitleSe_ = &LoadGameSound("resources/Sounds/BackTitle.mp3");
	bgmInstance_.emplace(NemoEngine::SoundPlay(*bgm_, bgmVolume_, true));
	defaultCamera_.SetFarZ(500.0f);

	skyDome_ = std::make_unique<SkyDome>();
	skyDome_->Initialize("resources/Models/SkySphere/skydemo.png", false, false);
	ground_ = std::make_unique<Ground>();
	ground_->Initialize();

	komaModel_ = LoadGameModel("resources/Models/Boss/koma.obj");
	komaHeadModel_ = LoadGameModel("resources/Models/Boss/komaHead.obj");
	const NemoEngine::Texture damageHeadTexture = NemoEngine::TextureLoad("resources/Models/Boss/BossDamageHead.png");
	for (NemoEngine::SubMesh& subMesh : komaHeadModel_.subMeshes_) {
		subMesh.texture = damageHeadTexture;
	}

	komaTransforms_[0] = { {1.0f, 1.0f, 1.0f}, NemoEngine::QuaternionMath::AxisAngle({ 0.0f, 0.0f, 1.0f }, 1.45f), { -2.2f, 0.65f, 7.3f } };
	komaTransforms_[1] = { {1.0f, 1.0f, 1.0f}, NemoEngine::QuaternionMath::AxisAngle({ 1.0f, 0.0f, 0.0f }, 1.57f), { 1.8f, 0.55f, 8.6f } };
	komaTransforms_[2] = { {1.0f, 1.0f, 1.0f}, NemoEngine::QuaternionMath::AxisAngle({ 0.0f, 0.0f, 1.0f }, -1.30f), { 0.2f, 0.7f, 10.2f } };
	headTransform_ = { {1.0f, 1.0f, 1.0f}, NemoEngine::QuaternionMath::AxisAngle({ 0.0f, 0.0f, 1.0f }, -1.42f), { 0.2f, 1.25f, 8.1f } };

	clearKachiSprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/ClearKe.png");
	clearKachiSprite_.material_.psoName = "Transparent";
	clearKachiSprite_.material_.enableLighting = false;
	clearChiSprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/ClearTi.png");
	clearChiSprite_.material_.psoName = "Transparent";
	clearChiSprite_.material_.enableLighting = false;
	clearKeyboardButtonSprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/ClearKeybordButton.png");
	clearKeyboardButtonSprite_.material_.psoName = "Transparent";
	clearKeyboardButtonSprite_.material_.enableLighting = false;
	clearPadButtonSprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/ClearPadButton.png");
	clearPadButtonSprite_.material_.psoName = "Transparent";
	clearPadButtonSprite_.material_.enableLighting = false;
}

void ResultScene::Update() {
	//=============調整値の反映=============
#ifdef _DEBUG
	NemoEngine::GetGlobalVariables()->Update();
#endif
	ApplyGlobalVariables();

	const float deltaTime = NemoEngine::GetDeltaTime();
	cameraTime_ += deltaTime;
	clearUiTime_ += deltaTime;
	if (!isClearKachiSePlayed_ && clearUiTime_ >= kClearKachiDelay) {
		NemoEngine::SoundPlay(*clearSe_, clearSeVolume_, false);
		isClearKachiSePlayed_ = true;
	}

	if (!isClearChiSePlayed_ && clearUiTime_ >= kClearChiDelay) {
		NemoEngine::SoundPlay(*clearSe_, clearSeVolume_, false);
		isClearChiSePlayed_ = true;
	}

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
	const bool canAcceptInput = clearUiTime_ >= kClearButtonDelay;
	const bool isRetryTriggered = canAcceptInput && (NemoEngine::IsKeyTrigger(DIK_R) || NemoEngine::IsPadTrigger(NemoEngine::PadButton::X));
	if (isRetryTriggered) {
		NemoEngine::SoundPlay(*enterSe_, enterSeVolume_, false);
		NemoEngine::ChangeScene(std::make_unique<GameScene>());
	}

	const bool isTitleEnterTriggered =
		canAcceptInput &&
		(NemoEngine::IsKeyTrigger(DIK_SPACE) || NemoEngine::IsKeyTrigger(DIK_RETURN) || NemoEngine::IsPadTrigger(NemoEngine::PadButton::A));
	if (isTitleEnterTriggered) {
		NemoEngine::SoundPlay(*enterSe_, enterSeVolume_, false);
		NemoEngine::ChangeScene(std::make_unique<TitleScene>());
	}

	const bool isTitleBackTriggered =
		canAcceptInput && (NemoEngine::IsKeyTrigger(DIK_ESCAPE) || NemoEngine::IsPadTrigger(NemoEngine::PadButton::B));
	if (isTitleBackTriggered) {
		NemoEngine::SoundPlay(*backTitleSe_, backTitleSeVolume_, false);
		NemoEngine::ChangeScene(std::make_unique<TitleScene>());
	}

#ifdef USE_IMGUI
	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: ClearScene");
	ImGui::Text("Space / Pad A: Title");
	ImGui::SeparatorText("クリア演出");
	bool changed = ImGui::DragFloat("勝の表示開始", &kClearKachiDelay, 0.01f);
	changed = ImGui::DragFloat("ちの表示開始", &kClearChiDelay, 0.01f) || changed;
	changed = ImGui::DragFloat("文字の出現時間", &kClearLetterAppearTime, 0.01f) || changed;
	changed = ImGui::DragFloat("ボタンの表示開始", &kClearButtonDelay, 0.01f) || changed;
	changed = ImGui::DragFloat("ボタンの出現時間", &kClearButtonAppearTime, 0.01f) || changed;
	changed = ImGui::DragFloat("BGM音量", &bgmVolume_, 0.01f) || changed;
	if (ImGui::CollapsingHeader("サウンド", ImGuiTreeNodeFlags_DefaultOpen)) {
		changed = ImGui::DragFloat("クリア文字SE", &clearSeVolume_, 0.01f) || changed;
		changed = ImGui::DragFloat("決定SE", &enterSeVolume_, 0.01f) || changed;
		changed = ImGui::DragFloat("タイトルへ戻るSE", &backTitleSeVolume_, 0.01f) || changed;
	}

	if (changed) {
		SyncGlobalVariables();
	}

	if (bgmInstance_) {
		bgmInstance_->SetVolume((std::max)(bgmVolume_, 0.0f));
	}

	if (ImGui::Button("クリア演出を保存")) {
		NemoEngine::GetGlobalVariables()->SaveFile(className);
	}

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

	const float letterAppearTime = (std::max)(kClearLetterAppearTime, 0.01f);
	const float kachiProgress = std::clamp((clearUiTime_ - kClearKachiDelay) / letterAppearTime, 0.0f, 1.0f);
	const float chiProgress = std::clamp((clearUiTime_ - kClearChiDelay) / letterAppearTime, 0.0f, 1.0f);
	const float kachiScale = std::lerp(1.12f, 1.0f, Ease::OutBack(kachiProgress));
	const float chiScale = std::lerp(1.12f, 1.0f, Ease::OutBack(chiProgress));
	const NemoEngine::Transform2D kachiTransform = {
		.scale{1280.0f * kachiScale, 720.0f * kachiScale},
		.rotation{0.0f},
		.position{640.0f, 360.0f},
	};
	const NemoEngine::Transform2D chiTransform = {
		.scale{1280.0f * chiScale, 720.0f * chiScale},
		.rotation{0.0f},
		.position{640.0f, 360.0f},
	};
	clearKachiSprite_.material_.color = { 1.0f, 1.0f, 1.0f, Ease::OutCubic(kachiProgress) };
	clearChiSprite_.material_.color = { 1.0f, 1.0f, 1.0f, Ease::OutCubic(chiProgress) };
	NemoEngine::DrawSprite(clearKachiSprite_, kachiTransform);
	NemoEngine::DrawSprite(clearChiSprite_, chiTransform);

	const float buttonAppearTime = (std::max)(kClearButtonAppearTime, 0.01f);
	const float buttonProgress = std::clamp((clearUiTime_ - kClearButtonDelay) / buttonAppearTime, 0.0f, 1.0f);
	const NemoEngine::Transform2D buttonTransform = {
		.scale{1280.0f, 720.0f},
		.rotation{0.0f},
		.position{640.0f, 360.0f},
	};
	if (NemoEngine::IsPadConnected()) {
		clearPadButtonSprite_.material_.color = { 1.0f, 1.0f, 1.0f, Ease::OutCubic(buttonProgress) };
		NemoEngine::DrawSprite(clearPadButtonSprite_, buttonTransform);
	} else {
		clearKeyboardButtonSprite_.material_.color = { 1.0f, 1.0f, 1.0f, Ease::OutCubic(buttonProgress) };
		NemoEngine::DrawSprite(clearKeyboardButtonSprite_, buttonTransform);
	}

}

void ResultScene::RegisterGlobalVariables() {
	NemoEngine::GlobalVariables* globalVariables = NemoEngine::GetGlobalVariables();
	globalVariables->CreatGroup(className);
	globalVariables->AddItem(className, "ClearKachiDelay", kClearKachiDelay);
	globalVariables->AddItem(className, "ClearChiDelay", kClearChiDelay);
	globalVariables->AddItem(className, "ClearLetterAppearTime", kClearLetterAppearTime);
	globalVariables->AddItem(className, "ClearButtonDelay", kClearButtonDelay);
	globalVariables->AddItem(className, "ClearButtonAppearTime", kClearButtonAppearTime);
	globalVariables->AddItem(className, "BgmVolume", bgmVolume_);
	globalVariables->AddItem(className, "ClearSeVolume", clearSeVolume_);
	globalVariables->AddItem(className, "EnterSeVolume", enterSeVolume_);
	globalVariables->AddItem(className, "BackTitleSeVolume", backTitleSeVolume_);
}

void ResultScene::ApplyGlobalVariables() {
	NemoEngine::GlobalVariables* globalVariables = NemoEngine::GetGlobalVariables();
	kClearKachiDelay = globalVariables->GetValue<float>(className, "ClearKachiDelay");
	kClearChiDelay = globalVariables->GetValue<float>(className, "ClearChiDelay");
	kClearLetterAppearTime = globalVariables->GetValue<float>(className, "ClearLetterAppearTime");
	kClearButtonDelay = globalVariables->GetValue<float>(className, "ClearButtonDelay");
	kClearButtonAppearTime = globalVariables->GetValue<float>(className, "ClearButtonAppearTime");
	bgmVolume_ = globalVariables->GetValue<float>(className, "BgmVolume");
	clearSeVolume_ = globalVariables->GetValue<float>(className, "ClearSeVolume");
	enterSeVolume_ = globalVariables->GetValue<float>(className, "EnterSeVolume");
	backTitleSeVolume_ = globalVariables->GetValue<float>(className, "BackTitleSeVolume");
}

void ResultScene::SyncGlobalVariables() {
	NemoEngine::GlobalVariables* globalVariables = NemoEngine::GetGlobalVariables();
	globalVariables->SetValue(className, "ClearKachiDelay", kClearKachiDelay);
	globalVariables->SetValue(className, "ClearChiDelay", kClearChiDelay);
	globalVariables->SetValue(className, "ClearLetterAppearTime", kClearLetterAppearTime);
	globalVariables->SetValue(className, "ClearButtonDelay", kClearButtonDelay);
	globalVariables->SetValue(className, "ClearButtonAppearTime", kClearButtonAppearTime);
	globalVariables->SetValue(className, "BgmVolume", bgmVolume_);
	globalVariables->SetValue(className, "ClearSeVolume", clearSeVolume_);
	globalVariables->SetValue(className, "EnterSeVolume", enterSeVolume_);
	globalVariables->SetValue(className, "BackTitleSeVolume", backTitleSeVolume_);
}
