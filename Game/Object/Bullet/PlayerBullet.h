#pragma once
#include "Engine/NemoEngine.h"

class PlayerBullet {
public:
	void Initialize(Vector3 spawnPoint);
	void Update();
	void Draw();
private:
	Model model_;
	Texture texture_;

	Transform transform_;
};

