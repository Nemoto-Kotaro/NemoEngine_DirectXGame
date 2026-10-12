#include "Ground.h"
#include "Game/Bootstrap/InitializeGame.h"

using namespace NemoEngine;

void Ground::Initialize() {
	object_.LoadModel("resources/Models/Stage/stage.obj");
	
}


void Ground::Draw() {
	object_.Draw();
}
