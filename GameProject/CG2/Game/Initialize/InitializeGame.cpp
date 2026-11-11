#include "InitializeGame.h"
#include "../Scene/GameScene.h"
#include <NemoEngine/NemoEngine.h>

using namespace NemoEngine;

void InitializeGame() {
	GetGlobalVariables()->LoadFiles();
	RegisterScene<GameScene>("Game");
}
