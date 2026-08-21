#include "Ground.h"

using namespace NemoEngine;

void Ground::Initialize() {
	model_ = ModelLoad("resources/Models/Stage/stage.obj");
	
}


void Ground::Draw() {
	DrawModel(model_, transform_);
}
