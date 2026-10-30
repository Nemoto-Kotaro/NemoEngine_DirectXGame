#include "PlayerBullet.h"
#include "Boss/Box.h"
#include "Game/Config/CollisionConfig.h"
#include <algorithm>
#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace NemoEngine;

void PlayerBullet::RegisterGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->CreateGroup("PlayerBullet");
	variables->AddItem("PlayerBullet", "lifeTime", lifeTime_);
	variables->AddItem("PlayerBullet", "colliderRadius", colliderRadius_);
	variables->AddItem("PlayerBullet", "energyColor", energyColor_);
	variables->AddItem("PlayerBullet", "intensity", intensity_);
	variables->AddItem("PlayerBullet", "flowSpeed", flowSpeed_);
	variables->AddItem("PlayerBullet", "rimPower", rimPower_);
	variables->AddItem("PlayerBullet", "glowScale", glowScale_);
}

void PlayerBullet::ApplyGlobalVariables() {
	auto* variables = GetGlobalVariables();
	variables->ApplyValue("PlayerBullet", "lifeTime", lifeTime_);
	variables->ApplyValue("PlayerBullet", "colliderRadius", colliderRadius_);
	variables->ApplyValue("PlayerBullet", "energyColor", energyColor_);
	variables->ApplyValue("PlayerBullet", "intensity", intensity_);
	variables->ApplyValue("PlayerBullet", "flowSpeed", flowSpeed_);
	variables->ApplyValue("PlayerBullet", "rimPower", rimPower_);
	variables->ApplyValue("PlayerBullet", "glowScale", glowScale_);
	intensity_ = (std::max)(intensity_, 0.0f);
	rimPower_ = (std::max)(rimPower_, 0.1f);
	glowScale_ = (std::max)(glowScale_, 1.01f);
	lifeTime_ = (std::max)(lifeTime_, 0.0f);
	colliderRadius_ = (std::max)(colliderRadius_, 0.0f);
}

void PlayerBullet::Initialize(const Vector3& spawnPoint, const Vector3& velocity) {
	Initialize(spawnPoint, velocity, 1, 1.0f, false);
}

void PlayerBullet::Initialize(const Vector3& spawnPoint, const Vector3& velocity, int32_t damage, float scale, bool isCharged) {
	isCharged_ = isCharged;
	damage_ = (std::max)(damage, int32_t{0});
	scale = (std::max)(scale, 0.01f);
	auto& collider = AddCollider(std::make_unique<SphereShape>(colliderRadius_ * scale));
	collider.SetLayer(CollisionLayer_PlayerBullet);
	collider.SetMask(CollisionLayer_Enemy);

	SetModel(NemoEngine::ModelLoad("resources/Models/Bullet/EnergySphere.obj"));
	for (size_t mesh = 0; mesh < GetModel().GetSubMeshCount(); ++mesh) {
		auto& material = GetModel().GetMaterial(mesh);
		material.SetSurface(SurfaceUV::EnergyOrb);
		material.color = {1.0f, 1.0f, 1.0f, 1.0f};
		material.enableLighting = false;
	}

	glowModel_ = GetModel();
	for (size_t mesh = 0; mesh < glowModel_.GetSubMeshCount(); ++mesh) {
		auto& material = glowModel_.GetMaterial(mesh);
		material.alphaMode = AlphaMode::kBlend;
		material.blendMode = BlendMode::kNormal;
	}

	deathTimer_ = lifeTime_;
	isDead_ = false;
	GetTransform().translate = spawnPoint;
	GetTransform().scale = { scale, scale, scale };

	GetTransform().rotation = QuaternionMath::Identity();
	velocity_ = velocity;
}



void PlayerBullet::Launch(const Vector3& velocity, int32_t damage, bool isCharged) {
	velocity_ = velocity;
	damage_ = (std::max)(damage, int32_t{0});
	isCharged_ = isCharged;
	deathTimer_ = lifeTime_;
	GetColliders().front()->SetSphereRadius(colliderRadius_ * GetTransform().scale.x);
}

void PlayerBullet::OnUpdate() {
	deathTimer_ -= NemoEngine::GetDeltaTime();
	if (deathTimer_ <= 0.0f) {
		isDead_ = true;
	}

	GetTransform().translate += velocity_ * NemoEngine::GetDeltaTime();
}

void PlayerBullet::OnCollision(const CollisionInfo& info) {
	if (isDead_) {
		return;
	}

	if (info.other->GetLayer() & CollisionLayer_Enemy) {
		if (auto* box = dynamic_cast<Box*>(info.GetOtherObject())) {
			box->TakeDamage(damage_, isCharged_, info.contactPoint);
		}

		isDead_ = true;
	}
}

void PlayerBullet::OnDraw() {
	struct Parameters {
		Vector3 cameraPosition;
		float intensity;
		Vector3 color;
		float flowSpeed;
		float rimPower;
		float shellPass;
		Vector2 padding{};
	};
	static_assert(sizeof(Parameters) == 48);
	Vector3 cameraPosition = GetTransform().translate + Vector3{0.0f, 0.0f, -10.0f};
	if (camera_) {
		cameraPosition = camera_->GetTransform().translate;
	}

	Parameters parameters{cameraPosition, intensity_, energyColor_, flowSpeed_, rimPower_, 0.0f};
	for (size_t mesh = 0; mesh < GetModel().GetSubMeshCount(); ++mesh) {
		GetModel().GetMaterial(mesh).SetShaderParameters(parameters);
	}

	DrawModel(GetModel(), GetTransform());
	parameters.shellPass = 1.0f;
	for (size_t mesh = 0; mesh < glowModel_.GetSubMeshCount(); ++mesh) {
		glowModel_.GetMaterial(mesh).SetShaderParameters(parameters);
	}

	Transform glowTransform = GetTransform();
	glowTransform.scale *= glowScale_;
	DrawModel(glowModel_, glowTransform);
}

void PlayerBullet::DebugImGui() {
#ifdef USE_IMGUI
	if (ImGui::CollapsingHeader("Bullet Shader")) {
		auto variables = GetGlobalVariables();
		if (ImGui::ColorEdit3("Energy Color", &energyColor_.x)) {
			variables->SetValue("PlayerBullet", "energyColor", energyColor_);
		}

		if (ImGui::DragFloat("Intensity", &intensity_, 0.01f, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
			variables->SetValue("PlayerBullet", "intensity", intensity_);
		}

		if (ImGui::DragFloat("Rim Power", &rimPower_, 0.05f, 0.1f, 10.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
			variables->SetValue("PlayerBullet", "rimPower", rimPower_);
		}

		if (ImGui::DragFloat("Glow Scale", &glowScale_, 0.01f, 1.01f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
			variables->SetValue("PlayerBullet", "glowScale", glowScale_);
		}

		if (ImGui::Button("Save Bullet Shader")) {
			variables->SaveFile("PlayerBullet");
		}

	}

#endif
}
