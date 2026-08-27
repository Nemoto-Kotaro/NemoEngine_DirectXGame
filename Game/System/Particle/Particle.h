#pragma once
#include "Engine/NemoEngine.h"
#include <string>
#include <vector>

// 1枚のテクスチャを使う、汎用的な3Dパーティクル管理クラス。
struct ParticleData {
	NemoEngine::Vector3 position{};
	NemoEngine::Vector3 velocity{};
	NemoEngine::Vector3 acceleration{};
	NemoEngine::Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
	float scale = 1.0f;
	float scaleVelocity = 0.0f;
	float elapsedTime = 0.0f;
	float lifeTime = 1.0f;
};

class Particle {
public:
	//=============基本処理=============

	void Initialize(const std::string& texturePath);
	void Update();
	void Draw(const NemoEngine::Camera& camera);
	void DrawScreenSpace(const NemoEngine::Camera& camera, float pixelsPerUnit);
	void Emit(const ParticleData& particle);
	void Clear();

private:
	//=============描画と粒の状態=============

	NemoEngine::Sprite sprite_;
	std::vector<ParticleData> particles_;
};
