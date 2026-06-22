#pragma once
#include "GameObject.h"
#include "Engine/NemoEngine.h"

class Player :public GameObject {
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
	static inline Vector3 kSize = { 1.0f,1.0f,1.0f };
	static Vector3 GetHelfSize() { return kSize / 2.0f; };

	const float kMoveLimitX = 7.0f;
	const float kMoveLimitY = 4.0f;


};

