#pragma once
#include "GameObject.h"
#include "Engine/NemoEngine.h"

class Player :public GameObject{
public:

	void Initialize() override;
	void Update() override;
	void Draw() override;

private:
	Model model_;
	Texture texture_;

	Transform transform_;
};

