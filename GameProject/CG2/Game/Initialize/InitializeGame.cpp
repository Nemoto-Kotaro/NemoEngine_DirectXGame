#include "InitializeGame.h"
#include "../Scene/GameScene.h"
#include "../Scene/ParticlePreviewScene.h"
#include "../Scene/ClickParticleScene.h"
#include <NemoEngine/NemoEngine.h>

using namespace NemoEngine;

void InitializeGame() {
	GetGlobalVariables()->LoadFiles();
	RegisterScene<GameScene>("Game");
	RegisterScene<ParticlePreviewScene>("ParticlePreview");
	RegisterScene<ClickParticleScene>("ClickParticle");
}
