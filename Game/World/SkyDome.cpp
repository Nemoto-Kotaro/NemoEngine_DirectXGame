#include "SkyDome.h"

using namespace NemoEngine;

void SkyDome::Initialize() {
	model_ = ModelLoad("resources/Models/SkySphere/ALSkySphere.obj");

}


void SkyDome::Draw() {
	DrawModel(model_,transform_);
}
