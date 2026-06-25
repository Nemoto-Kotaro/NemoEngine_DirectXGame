#include "SkyDome.h"

void SkyDome::Initialize() {
	model_ = NemoEngine::ModelLoad("resources/Models/SkySphere/ALSkySphere.obj");

}


void SkyDome::Draw() {
	NemoEngine::DrawModel(model_,transform_);
}