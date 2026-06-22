#pragma once
#include "GameObject.h"
#include "Engine/NemoEngine.h"
#include "Bullet/PlayerBullet.h"
#include <list>

class Player :public GameObject {
public:

	void Initialize() override;
	void Update() override;
	void Draw() override;


	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();

private:
	void Move();
	void Rotate();
	void Attack();
	void BulletUpdate();

private:
	static const inline char* className = "Player";

	Model model_;
	Texture texture_;
	Transform transform_;
	static inline Vector3 kSize = { 1.0f,1.0f,1.0f };
	static Vector3 GetHalfSize() { return kSize / 2.0f; };

	//======基礎行動移動など======

	static inline float kCharacterSpeed = 0.2f;

	const float kMoveLimitX = 7.0f;
	const float kMoveLimitY = 4.0f;

	static inline float kRotSpeed = 1.0f;


	//======弾======
	std::list< std::unique_ptr<PlayerBullet>> bullets_;
	static inline float kBulletSpeed = 3.0f;
	Vector3 bulletVelocity_ = {0.0f,0.0f,kBulletSpeed};
};

