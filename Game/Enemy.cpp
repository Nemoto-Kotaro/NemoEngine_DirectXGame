#include "Enemy.h"


void  Enemy::Initialize(Camera* camera) {
	camera_ = camera;
	sprite_.texture_ = texture;
}

void Enemy::Update() {
	// Blackboardに状態を書く
	blackboard_.SetValue("IsNear", isEnemyNear_);

	// BTを実行
	btComponent_.Tick();
#ifdef USE_IMGUI
	ImGui::Begin("Enemy");
	ImGuiUtility::EditTransform2D(transform_, "enemyTrans");
	ImGui::End();
#endif // USE_IMGUI


}

void Enemy::Draw() {
	NemoEngine::DrawSprite(sprite_, transform_);
}