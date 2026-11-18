#include "Ground.h"
#include "Game/Initialize/InitializeGame.h"

using namespace NemoEngine;

void Ground::Initialize() {
	object_.LoadModel("Resources/Models/Stage/stage.obj");
	
}


void Ground::Draw() {
	if (object_.HasVisual()) {
		DrawModel(object_.GetModel(), object_.GetWorldMatrix(), RenderDimension::Render3D);
	}
}
