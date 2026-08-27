#include "TitleScene.h"
#include "GameScene.h"
#include "Game/Initialize/InitializeGame.h"
#include "Engine/NemoEngine.h"
#include <algorithm>
#include <cmath>

TitleScene::~TitleScene() {
	if (bgmInstance_) {
		bgmInstance_->Stop();
	}

}

void TitleScene::Initialize() {
	RegisterGlobalVariables();
	ApplyGlobalVariables();
	bgm_ = &LoadGameSound("resources/Sounds/TitleBGM.mp3");
	enterSe_ = &LoadGameSound("resources/Sounds/Enter.mp3");
	bgmInstance_.emplace(NemoEngine::SoundPlay(*bgm_, bgmVolume_, true));
	defaultCamera_.SetFarZ(500.0f);

	skyDome_ = std::make_unique<SkyDome>();
	skyDome_->Initialize();
	ground_ = std::make_unique<Ground>();
	ground_->Initialize();

	bossKomaModel_ = LoadGameModel("resources/Models/Boss/koma.obj");
	bossKomaHeadModel_ = LoadGameModel("resources/Models/Boss/komaHead.obj");

	//=============タイトルUI=============
	gameTitleSprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/GameTitle.png");
	gameTitleSprite_.material_.psoName = "Transparent";
	gameTitleSprite_.material_.enableLighting = false;
	keyboardButtonSprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/TitleKeybordButton.png");
	keyboardButtonSprite_.material_.psoName = "Transparent";
	keyboardButtonSprite_.material_.enableLighting = false;
	padButtonSprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/TitlePadButton.png");
	padButtonSprite_.material_.psoName = "Transparent";
	padButtonSprite_.material_.enableLighting = false;
}

void TitleScene::Update() {
	//=============調整値の反映=============
#ifdef _DEBUG
	NemoEngine::GetGlobalVariables()->Update();
#endif
	ApplyGlobalVariables();

	//=============ゲーム終了入力=============
	if (NemoEngine::IsKeyTrigger(DIK_ESCAPE)) {
		NemoEngine::RequestExit();
		return;
	}

	// ============================================================
	// タイトル演出の調整
	// ============================================================
#ifdef USE_IMGUI
	ImGui::Begin("Title Setting");
	bool changed = ImGui::DragFloat3("Camera Target", &cameraTarget_.x, 0.1f);
	changed = ImGui::DragFloat("Camera Orbit Speed", &cameraOrbitSpeed_, 0.01f) || changed;
	changed = ImGui::DragFloat("Camera Orbit Angle", &cameraOrbitAngle_, 0.01f) || changed;
	changed = ImGui::DragFloat("Camera Distance", &cameraDistance_, 0.1f) || changed;
	changed = ImGui::DragFloat("Camera Height", &cameraHeight_, 0.1f) || changed;
	ImGui::SeparatorText("Boss Motion");
	changed = ImGui::DragFloat3("Boss Base Position", &bossBasePosition_.x, 0.1f) || changed;
	changed = ImGui::DragFloat("Boss Slide Speed", &bossSlideSpeed_, 0.01f) || changed;
	changed = ImGui::DragFloat("Boss Slide Amplitude", &bossSlideAmplitude_, 0.1f) || changed;
	changed = ImGui::DragFloat("Boss Depth Speed", &bossDepthSpeed_, 0.01f) || changed;
	changed = ImGui::DragFloat("Boss Depth Amplitude", &bossDepthAmplitude_, 0.1f) || changed;
	changed = ImGui::DragFloat("Boss Rotation Speed", &bossRotationSpeed_, 0.01f) || changed;
	ImGui::SeparatorText("Title UI");
	changed = ImGui::DragFloat2("タイトル XY", &gameTitleOffset_.x, 1.0f) || changed;
	changed = ImGui::DragFloat("タイトル 透明度", &gameTitleAlpha_, 0.01f, 0.0f, 1.0f) || changed;
	changed = ImGui::DragFloat("タイトル ぼよん速度", &gameTitleBounceSpeed_, 0.01f) || changed;
	changed = ImGui::DragFloat("タイトル ぼよん量", &gameTitleBounceAmount_, 0.001f) || changed;
	changed = ImGui::DragFloat2("キーボード表示 XY", &keyboardButtonOffset_.x, 1.0f) || changed;
	changed = ImGui::DragFloat("キーボード表示 透明度", &keyboardButtonAlpha_, 0.01f, 0.0f, 1.0f) || changed;
	changed = ImGui::DragFloat2("PAD表示 XY", &padButtonOffset_.x, 1.0f) || changed;
	changed = ImGui::DragFloat("PAD表示 透明度", &padButtonAlpha_, 0.01f, 0.0f, 1.0f) || changed;
	changed = ImGui::DragFloat("ボタン 点滅速度", &buttonBlinkSpeed_, 0.01f) || changed;
	changed = ImGui::DragFloat("ボタン 最小透明度率", &buttonBlinkMinAlphaRate_, 0.01f, 0.0f, 1.0f) || changed;
	changed = ImGui::DragFloat("BGM音量", &bgmVolume_, 0.01f) || changed;
	if (ImGui::CollapsingHeader("サウンド", ImGuiTreeNodeFlags_DefaultOpen)) {
		changed = ImGui::DragFloat("決定SE", &enterSeVolume_, 0.01f) || changed;
	}

	if (changed) {
		SyncGlobalVariables();
	}

	if (bgmInstance_) {
		bgmInstance_->SetVolume((std::max)(bgmVolume_, 0.0f));
	}

	if (ImGui::Button("タイトル設定を保存")) {
		NemoEngine::GetGlobalVariables()->SaveFile(className);
	}

	ImGui::End();

	ImGui::Begin("Scene Debug");
	ImGui::Text("Current Scene: TitleScene");
	ImGui::Text("Enter / Space / Pad A or Start: Start");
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
	constexpr float komaHeight = 1.075f;
	for (size_t i = 0; i < bossKomaTransforms_.size(); ++i) {
		bossKomaTransforms_[i] = bossDisplayTransform;
		const NemoEngine::Vector3 localPosition = { 0.0f, komaHeight * (static_cast<float>(i) + 0.5f), 0.0f };
		bossKomaTransforms_[i].translate += NemoEngine::QuaternionMath::RotateVector(bossDisplayTransform.rotation, localPosition);
	}

	bossHeadTransform_ = bossDisplayTransform;
	constexpr float headHeight = komaHeight * 3.0f + 0.525f;
	bossHeadTransform_.translate += NemoEngine::QuaternionMath::RotateVector(bossDisplayTransform.rotation, { 0.0f, headHeight, 0.0f });

	//=============ゲーム開始入力=============
	const bool isStartTriggered = NemoEngine::IsKeyTrigger(DIK_RETURN) || NemoEngine::IsKeyTrigger(DIK_SPACE) || NemoEngine::IsPadTrigger(NemoEngine::PadButton::A) || NemoEngine::IsPadTrigger(NemoEngine::PadButton::Start);
	if (isStartTriggered) {
		NemoEngine::SoundPlay(*enterSe_, enterSeVolume_, false);
		NemoEngine::FadeInOutSetting fadeSetting;
		fadeSetting.pauseNextSceneDuringFadeIn = false;
		NemoEngine::ChangeScene(std::make_unique<GameScene>(), fadeSetting);
	}

}

void TitleScene::Draw() {
	AxisDraw();
	skyDome_->Draw();
	ground_->Draw();
	for (const NemoEngine::Transform& transform : bossKomaTransforms_) {
		NemoEngine::DrawModel(bossKomaModel_, transform);
	}

	NemoEngine::DrawModel(bossKomaHeadModel_, bossHeadTransform_);

	//=============タイトルUI=============
	const float bounceScale = 1.0f + std::sin(cameraTime_ * gameTitleBounceSpeed_) * gameTitleBounceAmount_;
	const NemoEngine::Transform2D gameTitleTransform = {
		.scale{1280.0f * bounceScale, 720.0f * bounceScale},
		.rotation{0.0f},
		.position{640.0f + gameTitleOffset_.x, 360.0f + gameTitleOffset_.y},
	};
	gameTitleSprite_.material_.color = { 1.0f, 1.0f, 1.0f, gameTitleAlpha_ };
	NemoEngine::DrawSprite(gameTitleSprite_, gameTitleTransform);

	const float blinkWave = 0.5f + 0.5f * std::sin(cameraTime_ * buttonBlinkSpeed_);
	const float blinkAlphaRate = std::lerp(std::clamp(buttonBlinkMinAlphaRate_, 0.0f, 1.0f), 1.0f, blinkWave);
	if (NemoEngine::IsPadConnected()) {
		const NemoEngine::Transform2D padButtonTransform = {
			.scale{1280.0f, 720.0f},
			.rotation{0.0f},
			.position{640.0f + padButtonOffset_.x, 360.0f + padButtonOffset_.y},
		};
		padButtonSprite_.material_.color = { 1.0f, 1.0f, 1.0f, padButtonAlpha_ * blinkAlphaRate };
		NemoEngine::DrawSprite(padButtonSprite_, padButtonTransform);
	} else {
		const NemoEngine::Transform2D keyboardButtonTransform = {
			.scale{1280.0f, 720.0f},
			.rotation{0.0f},
			.position{640.0f + keyboardButtonOffset_.x, 360.0f + keyboardButtonOffset_.y},
		};
		keyboardButtonSprite_.material_.color = { 1.0f, 1.0f, 1.0f, keyboardButtonAlpha_ * blinkAlphaRate };
		NemoEngine::DrawSprite(keyboardButtonSprite_, keyboardButtonTransform);
	}

}

void TitleScene::RegisterGlobalVariables() {
	NemoEngine::GlobalVariables* globalVariables = NemoEngine::GetGlobalVariables();
	globalVariables->CreatGroup(className);
	globalVariables->AddItem(className, "CameraTarget", cameraTarget_);
	globalVariables->AddItem(className, "CameraOrbitSpeed", cameraOrbitSpeed_);
	globalVariables->AddItem(className, "CameraOrbitAngle", cameraOrbitAngle_);
	globalVariables->AddItem(className, "CameraDistance", cameraDistance_);
	globalVariables->AddItem(className, "CameraHeight", cameraHeight_);
	globalVariables->AddItem(className, "BossBasePosition", bossBasePosition_);
	globalVariables->AddItem(className, "BossSlideSpeed", bossSlideSpeed_);
	globalVariables->AddItem(className, "BossSlideAmplitude", bossSlideAmplitude_);
	globalVariables->AddItem(className, "BossDepthSpeed", bossDepthSpeed_);
	globalVariables->AddItem(className, "BossDepthAmplitude", bossDepthAmplitude_);
	globalVariables->AddItem(className, "BossRotationSpeed", bossRotationSpeed_);
	globalVariables->AddItem(className, "GameTitleOffsetX", gameTitleOffset_.x);
	globalVariables->AddItem(className, "GameTitleOffsetY", gameTitleOffset_.y);
	globalVariables->AddItem(className, "GameTitleAlpha", gameTitleAlpha_);
	globalVariables->AddItem(className, "GameTitleBounceSpeed", gameTitleBounceSpeed_);
	globalVariables->AddItem(className, "GameTitleBounceAmount", gameTitleBounceAmount_);
	globalVariables->AddItem(className, "KeyboardButtonOffsetX", keyboardButtonOffset_.x);
	globalVariables->AddItem(className, "KeyboardButtonOffsetY", keyboardButtonOffset_.y);
	globalVariables->AddItem(className, "KeyboardButtonAlpha", keyboardButtonAlpha_);
	globalVariables->AddItem(className, "PadButtonOffsetX", padButtonOffset_.x);
	globalVariables->AddItem(className, "PadButtonOffsetY", padButtonOffset_.y);
	globalVariables->AddItem(className, "PadButtonAlpha", padButtonAlpha_);
	globalVariables->AddItem(className, "ButtonBlinkSpeed", buttonBlinkSpeed_);
	globalVariables->AddItem(className, "ButtonBlinkMinAlphaRate", buttonBlinkMinAlphaRate_);
	globalVariables->AddItem(className, "BgmVolume", bgmVolume_);
	globalVariables->AddItem(className, "EnterSeVolume", enterSeVolume_);
}

void TitleScene::ApplyGlobalVariables() {
	NemoEngine::GlobalVariables* globalVariables = NemoEngine::GetGlobalVariables();
	cameraTarget_ = globalVariables->GetValue<NemoEngine::Vector3>(className, "CameraTarget");
	cameraOrbitSpeed_ = globalVariables->GetValue<float>(className, "CameraOrbitSpeed");
	cameraOrbitAngle_ = globalVariables->GetValue<float>(className, "CameraOrbitAngle");
	cameraDistance_ = globalVariables->GetValue<float>(className, "CameraDistance");
	cameraHeight_ = globalVariables->GetValue<float>(className, "CameraHeight");
	bossBasePosition_ = globalVariables->GetValue<NemoEngine::Vector3>(className, "BossBasePosition");
	bossSlideSpeed_ = globalVariables->GetValue<float>(className, "BossSlideSpeed");
	bossSlideAmplitude_ = globalVariables->GetValue<float>(className, "BossSlideAmplitude");
	bossDepthSpeed_ = globalVariables->GetValue<float>(className, "BossDepthSpeed");
	bossDepthAmplitude_ = globalVariables->GetValue<float>(className, "BossDepthAmplitude");
	bossRotationSpeed_ = globalVariables->GetValue<float>(className, "BossRotationSpeed");
	gameTitleOffset_.x = globalVariables->GetValue<float>(className, "GameTitleOffsetX");
	gameTitleOffset_.y = globalVariables->GetValue<float>(className, "GameTitleOffsetY");
	gameTitleAlpha_ = globalVariables->GetValue<float>(className, "GameTitleAlpha");
	gameTitleBounceSpeed_ = globalVariables->GetValue<float>(className, "GameTitleBounceSpeed");
	gameTitleBounceAmount_ = globalVariables->GetValue<float>(className, "GameTitleBounceAmount");
	keyboardButtonOffset_.x = globalVariables->GetValue<float>(className, "KeyboardButtonOffsetX");
	keyboardButtonOffset_.y = globalVariables->GetValue<float>(className, "KeyboardButtonOffsetY");
	keyboardButtonAlpha_ = globalVariables->GetValue<float>(className, "KeyboardButtonAlpha");
	padButtonOffset_.x = globalVariables->GetValue<float>(className, "PadButtonOffsetX");
	padButtonOffset_.y = globalVariables->GetValue<float>(className, "PadButtonOffsetY");
	padButtonAlpha_ = globalVariables->GetValue<float>(className, "PadButtonAlpha");
	buttonBlinkSpeed_ = globalVariables->GetValue<float>(className, "ButtonBlinkSpeed");
	buttonBlinkMinAlphaRate_ = globalVariables->GetValue<float>(className, "ButtonBlinkMinAlphaRate");
	bgmVolume_ = globalVariables->GetValue<float>(className, "BgmVolume");
	enterSeVolume_ = globalVariables->GetValue<float>(className, "EnterSeVolume");
}

void TitleScene::SyncGlobalVariables() {
	NemoEngine::GlobalVariables* globalVariables = NemoEngine::GetGlobalVariables();
	globalVariables->SetValue(className, "CameraTarget", cameraTarget_);
	globalVariables->SetValue(className, "CameraOrbitSpeed", cameraOrbitSpeed_);
	globalVariables->SetValue(className, "CameraOrbitAngle", cameraOrbitAngle_);
	globalVariables->SetValue(className, "CameraDistance", cameraDistance_);
	globalVariables->SetValue(className, "CameraHeight", cameraHeight_);
	globalVariables->SetValue(className, "BossBasePosition", bossBasePosition_);
	globalVariables->SetValue(className, "BossSlideSpeed", bossSlideSpeed_);
	globalVariables->SetValue(className, "BossSlideAmplitude", bossSlideAmplitude_);
	globalVariables->SetValue(className, "BossDepthSpeed", bossDepthSpeed_);
	globalVariables->SetValue(className, "BossDepthAmplitude", bossDepthAmplitude_);
	globalVariables->SetValue(className, "BossRotationSpeed", bossRotationSpeed_);
	globalVariables->SetValue(className, "GameTitleOffsetX", gameTitleOffset_.x);
	globalVariables->SetValue(className, "GameTitleOffsetY", gameTitleOffset_.y);
	globalVariables->SetValue(className, "GameTitleAlpha", gameTitleAlpha_);
	globalVariables->SetValue(className, "GameTitleBounceSpeed", gameTitleBounceSpeed_);
	globalVariables->SetValue(className, "GameTitleBounceAmount", gameTitleBounceAmount_);
	globalVariables->SetValue(className, "KeyboardButtonOffsetX", keyboardButtonOffset_.x);
	globalVariables->SetValue(className, "KeyboardButtonOffsetY", keyboardButtonOffset_.y);
	globalVariables->SetValue(className, "KeyboardButtonAlpha", keyboardButtonAlpha_);
	globalVariables->SetValue(className, "PadButtonOffsetX", padButtonOffset_.x);
	globalVariables->SetValue(className, "PadButtonOffsetY", padButtonOffset_.y);
	globalVariables->SetValue(className, "PadButtonAlpha", padButtonAlpha_);
	globalVariables->SetValue(className, "ButtonBlinkSpeed", buttonBlinkSpeed_);
	globalVariables->SetValue(className, "ButtonBlinkMinAlphaRate", buttonBlinkMinAlphaRate_);
	globalVariables->SetValue(className, "BgmVolume", bgmVolume_);
	globalVariables->SetValue(className, "EnterSeVolume", enterSeVolume_);
}
