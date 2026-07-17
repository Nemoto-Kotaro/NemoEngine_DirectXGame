#include "Ground.h"

using namespace NemoEngine;

void Ground::Initialize() {
	model_ = ModelLoad("resources/Models/Ground/Ground.obj");

}


void Ground::Draw() {
	DrawModel(model_, transform_);
}
