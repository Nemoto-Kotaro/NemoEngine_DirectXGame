#include "InitializeGame.h"
#include "Engine/NemoEngine.h"

using namespace NemoEngine;

void InitializeGame() {
	GetGlobalVariables()->LoadFiles();
}
