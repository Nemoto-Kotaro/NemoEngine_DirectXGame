#include "ShockWave.h"
#include <algorithm>

using namespace NemoEngine;

void ShockWave::Initialize(const Model& model, const Vector3& position) {
	// インスタンスごとに色と透明度を持つため、モデルはここで複製する。
	model_ = model;
	model_.subMeshes_[0].material.psoName = "Transparent";
	model_.subMeshes_[0].material.enableLighting = false;

	worldTransform_ = Transform::Identity();
	worldTransform_.translate = position;
	worldTransform_.translate.y = 0.0f;
	visualTransform_ = Transform::Identity();

	collider_.SetOwner(this);
	collider_.SetShape(std::make_unique<RingShape>(0.0f, kStartRadius, kColliderHalfHeight));
	collider_.SetOffset({ 0.0f, kColliderHalfHeight, 0.0f });
	collider_.SetLayer(CollisionLayer_BossShockWave);
	collider_.SetMask(CollisionLayer_Player);
	collider_.SetEnabled(true);
}

void ShockWave::Update() {
	if (isFinished_) {
		return;
	}

	elapsedTime_ += GetDeltaTime();
	const float t = std::clamp(elapsedTime_ / (std::max)(kDuration, 0.01f), 0.0f, 1.0f);
	const float outerRadius = std::lerp(kStartRadius, kMaxRadius, t);
	const float innerRadius = (std::max)(0.0f, outerRadius - kThickness);
	const float fadeStart = std::clamp(kFadeStart, 0.0f, 0.99f);
	const float alpha = t <= fadeStart ? 1.0f : 1.0f - (t - fadeStart) / (1.0f - fadeStart);

	// Cylinder.obj は直径 1m・高さ 0.5m を基準にしている。
	visualTransform_.translate = worldTransform_.translate + Vector3{ 0.0f, kVisualHeight * 0.5f, 0.0f };
	visualTransform_.scale = { outerRadius * 2.0f, kVisualHeight * 2.0f, outerRadius * 2.0f };
	collider_.SetRingRadii(innerRadius, outerRadius);
	collider_.SetRingHalfHeight(kColliderHalfHeight);
	model_.subMeshes_[0].material.color = { kColor.x, kColor.y, kColor.z, alpha };

	if (t >= 1.0f) {
		isFinished_ = true;
		collider_.SetEnabled(false);
	}
}

void ShockWave::Draw() {
	if (!isFinished_) {
		DrawModel(model_, visualTransform_);
	}
}

void ShockWave::RegisterGlobalVariables() {
	GetGlobalVariables()->CreatGroup(className);
	GetGlobalVariables()->AddItem(className, "StartRadius", kStartRadius);
	GetGlobalVariables()->AddItem(className, "MaxRadius", kMaxRadius);
	GetGlobalVariables()->AddItem(className, "Thickness", kThickness);
	GetGlobalVariables()->AddItem(className, "Duration", kDuration);
	GetGlobalVariables()->AddItem(className, "FadeStart", kFadeStart);
	GetGlobalVariables()->AddItem(className, "VisualHeight", kVisualHeight);
	GetGlobalVariables()->AddItem(className, "ColliderHalfHeight", kColliderHalfHeight);
	GetGlobalVariables()->AddItem(className, "Damage", kDamage);
	GetGlobalVariables()->AddItem(className, "Color", kColor);
}

void ShockWave::ApplyGlobalVariables() {
	kStartRadius = GetGlobalVariables()->GetValue<float>(className, "StartRadius");
	kMaxRadius = GetGlobalVariables()->GetValue<float>(className, "MaxRadius");
	kThickness = GetGlobalVariables()->GetValue<float>(className, "Thickness");
	kDuration = GetGlobalVariables()->GetValue<float>(className, "Duration");
	kFadeStart = GetGlobalVariables()->GetValue<float>(className, "FadeStart");
	kVisualHeight = GetGlobalVariables()->GetValue<float>(className, "VisualHeight");
	kColliderHalfHeight = GetGlobalVariables()->GetValue<float>(className, "ColliderHalfHeight");
	kDamage = GetGlobalVariables()->GetValue<int32_t>(className, "Damage");
	kColor = GetGlobalVariables()->GetValue<Vector3>(className, "Color");
}

void ShockWave::ImGuiSetting() {
#ifdef USE_IMGUI
	ImGui::Text("広がり時間を大きくすると衝撃波は遅くなります。");
	const bool changed =
		ImGui::DragFloat("開始半径", &kStartRadius, 0.05f, 0.1f, 5.0f) |
		ImGui::DragFloat("最大半径", &kMaxRadius, 0.1f, 1.0f, 30.0f) |
		ImGui::DragFloat("広がり時間（大きいほど遅い）", &kDuration, 0.01f, 0.05f, 3.0f) |
		ImGui::DragFloat("波の幅", &kThickness, 0.05f, 0.1f, 3.0f) |
		ImGui::DragFloat("薄くなり始める割合", &kFadeStart, 0.01f, 0.0f, 0.99f) |
		ImGui::DragFloat("見た目の高さ", &kVisualHeight, 0.01f, 0.01f, 1.0f) |
		ImGui::DragFloat("当たり判定の高さ", &kColliderHalfHeight, 0.01f, 0.01f, 1.0f) |
		ImGui::DragInt("衝撃波ダメージ", &kDamage, 1.0f, 1, 100) |
		ImGui::ColorEdit3("衝撃波の色", &kColor.x);
	if (changed) {
		GetGlobalVariables()->SetValue(className, "StartRadius", kStartRadius);
		GetGlobalVariables()->SetValue(className, "MaxRadius", kMaxRadius);
		GetGlobalVariables()->SetValue(className, "Thickness", kThickness);
		GetGlobalVariables()->SetValue(className, "Duration", kDuration);
		GetGlobalVariables()->SetValue(className, "FadeStart", kFadeStart);
		GetGlobalVariables()->SetValue(className, "VisualHeight", kVisualHeight);
		GetGlobalVariables()->SetValue(className, "ColliderHalfHeight", kColliderHalfHeight);
		GetGlobalVariables()->SetValue(className, "Damage", kDamage);
		GetGlobalVariables()->SetValue(className, "Color", kColor);
	}
#endif
}
