#include "InitializeGame.h"
#include "Engine/NemoEngine.h"

void InitializeGame() {
	NemoEngine::GetGlobalVariables()->LoadFiles();
}