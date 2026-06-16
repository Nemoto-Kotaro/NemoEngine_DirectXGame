#pragma once
#include "Engine/NemoEngine.h"

class Player {
public:
	Vector2 size_ = { 100.0f,100.0f };

	Transform2D transform_ = { {size_.x,size_.y},0.0f,{100.0f,100.0f} };
	Texture texture = NemoEngine::TextureLoad("resources/Textures/Idle.png");
	Sprite sprite_;

	Camera* camera_;


	void Initialize(Camera* camera);
	void Update();
	void Draw();




private:
	static inline const float speed_ = 200.0f;
};

