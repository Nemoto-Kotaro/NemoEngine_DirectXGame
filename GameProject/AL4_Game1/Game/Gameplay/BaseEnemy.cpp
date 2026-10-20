#include "BaseEnemy.h"
#define NOMINMAX
#include "Player.h"
#include "Game/Scene/GameScene.h"

#include <NemoEngine/Core/Utility/Easing/Easing.h>
#include <cmath>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>

using namespace NemoEngine;





void BaseEnemy::UpdateMatrix() { worldTransform_.rotation = QuaternionMath::FromEuler(rotation_); }


void BaseEnemy::Draw() { model_->Draw(worldTransform_); }





///=============取得関数=============

Vector3 BaseEnemy::GetWorldPosition() {
	Vector3 worldPos;
	worldPos.x = worldTransform_.translate.x;
	worldPos.y = worldTransform_.translate.y;
	worldPos.z = worldTransform_.translate.z;

	return worldPos;
}

AABB BaseEnemy::GetAABB() { const Vector2 size = GetSize(); const Vector3 half{size.x / 2, size.y / 2, size.x / 2}; return {GetWorldPosition() - half, GetWorldPosition() + half}; }