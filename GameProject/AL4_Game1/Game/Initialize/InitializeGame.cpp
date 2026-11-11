#include "InitializeGame.h"
#include "../Scene/GameScene.h"
#include <NemoEngine/NemoEngine.h>

using namespace NemoEngine;

void InitializeGame() {
#ifdef NEMO_DEV_TOOLS
	GetGlobalVariables()->SetDirectoryPath(AL4_GLOBAL_VARIABLES_DIRECTORY);
#endif

	GetGlobalVariables()->LoadFiles();
	RegisterScene<GameScene>("Game");
}
