#include "InitializeGame.h"
#include <NemoEngine/NemoEngine.h>

using namespace NemoEngine;

void InitializeGame() {
	GetGlobalVariables()->LoadFiles();
}
