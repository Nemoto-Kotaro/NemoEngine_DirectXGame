#include "Ground.h"

void Ground::Initialize() {
	model_ = NemoEngine::ModelLoad("resources/Models/Ground/Ground.obj");

}


void Ground::Draw() {
	NemoEngine::DrawModel(model_, transform_);
}