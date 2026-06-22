#pragma once
#include "GameObject.h"
#include "Engine/NemoEngine.h"

class Player :public GameObject{
public:

	void Initialize() override;
	void Update() override;
	void Draw() override;


	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();

private:
	static const inline char* className = "Player";

	Model model_;
	Texture texture_;
	Transform transform_;


	static inline float kCharacterSpeed = 0.2f;

};

