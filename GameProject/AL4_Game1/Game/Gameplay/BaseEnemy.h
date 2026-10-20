#pragma once

#include "Character.h"
#include <NemoEngine/NemoEngine.h>

class Player;
class GameScene;

using namespace NemoEngine;

class BaseEnemy {
public:

	// デスフラグ
	bool isDead_ = false;

	NemoEngine::Transform worldTransform_;
	NemoEngine::Vector3 rotation_{};
	NemoEngine::Model* model_ = nullptr;
	
	GameScene* gameScene_ = nullptr;

	bool isCollisionDisabled_ = false;

	virtual NemoEngine::Vector2 GetSize() = 0;

public:
	virtual ~BaseEnemy() = default;
	virtual void Initialize(Model* model, GameScene* gameScene, const NemoEngine::Vector3& position) = 0;
	virtual void Update() = 0;
	void UpdateMatrix();
	void Draw();

	virtual void OnCollision(Player* player) = 0;
	bool IsDead() const { return isDead_; };
	bool IsCollisionDisabled() const { return isCollisionDisabled_; };

	NemoEngine::Vector3 GetWorldPosition();
	NemoEngine::AABB GetAABB();
};
