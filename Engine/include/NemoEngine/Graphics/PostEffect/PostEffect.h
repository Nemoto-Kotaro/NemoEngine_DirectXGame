#pragma once
#include <NemoEngine/Graphics/Material/Material.h>
#include <string>

namespace NemoEngine {

// 1回の適用に使う設定。呼び出し時にコピーするのでローカル変数でも渡せる。
struct PostEffect {
	std::string pipelineName;
	Material parameters;
};

struct FogParameters {
	Vector3 color = {0.5f, 0.5f, 0.5f};
	float startDistance = 20.0f;
	float endDistance = 100.0f;
	float strength = 1.0f;

	void SetColor(const Vector3& fogColor) { color = fogColor; }
};

struct DepthOfFieldParameters {
	float focusDistance = 20.0f;
	float focusRange = 5.0f;
	float blurDistance = 20.0f;
	float maxBlurRadius = 6.0f; // ピクセル単位。
};

struct BloomParameters {
	float threshold = 0.55f;
	float intensity = 0.8f;
	float radius = 5.0f;
	float padding = 0.0f;
};

static_assert(sizeof(FogParameters) == 24 && offsetof(FogParameters, endDistance) == 16);
static_assert(sizeof(DepthOfFieldParameters) == 16);

// FogとDepthOfFieldは不透明描画後、それ以外は透明描画後に適用する。各段階で呼び出し順。UIは対象外。
void ApplyPostEffect(const PostEffect& effect);

template<class T>
void ApplyPostEffect(const std::string& pipelineName, const T& parameters) {
	PostEffect effect;
	effect.pipelineName = pipelineName;
	effect.parameters.SetShaderParameters(parameters);
	ApplyPostEffect(effect);
}

}
