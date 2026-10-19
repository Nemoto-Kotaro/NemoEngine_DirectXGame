#pragma once
#include <NemoEngine/Physics/Collision/Collider.h>
#include <NemoEngine/Physics/Collision/CollisionInformation.h>
#include <vector>

namespace NemoEngine {

class CollisionManager {
public:
	// 毎フレームクリアして積み上げ、判定が終わるまでに対象が消えるとエラー
	void ClearColliders() { colliders_.clear(); }
	void AddCollider(Collider& collider) { colliders_.push_back(&collider); }
	void AddObject(Object3D& object);
	const std::vector<Collider*>& GetColliders() const { return colliders_; }

	// 同じ衝突を両側から扱えるよう、A→BとB→Aの結果を返す
	std::vector<CollisionInfo> CheckAllCollisions() const;
	// 所有元の Object3D へ衝突結果を通知する。単独 Collider には通知しない。
	std::vector<CollisionInfo> CheckAndNotify() const;
private:
	std::vector<Collider*> colliders_;
	void CheckCollisionPair(const Collider& colliderA, const Collider& colliderB, std::vector<CollisionInfo>& results) const;
};

} // namespace NemoEngine

