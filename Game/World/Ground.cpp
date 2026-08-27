#include "Ground.h"
#include "Game/Initialize/InitializeGame.h"

using namespace NemoEngine;

void Ground::Initialize() {
	model_ = LoadGameModel("resources/Models/Stage/stage.obj");
	
}


void Ground::Draw() {
	DrawModel(model_, transform_);
}
