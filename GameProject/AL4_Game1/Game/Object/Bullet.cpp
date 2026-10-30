#include "Bullet.h"

using namespace NemoEngine;

void Bullet::OnDraw() {
	NemoEngine::DrawModel(GetModel(), GetTransform());
}