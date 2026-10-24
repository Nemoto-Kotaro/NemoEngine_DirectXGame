#pragma once

#include <NemoEngine/Assets/Model/Model.h>
#include <NemoEngine/Physics/Collision/CollisionManager.h>

namespace NemoEngine {

// 衝突判定とは独立した、開発用ワイヤーフレーム表示。
class CollisionDebugDrawer {
public:
	void Draw(const CollisionManager& collisions);
	void Draw(const Collider& collider);

private:
	void InitializeModels();
	bool initialized_ = false;
	Model sphereModel_;
	Model cylinderModel_;
	Model cubeModel_;
};

} // namespace NemoEngine
