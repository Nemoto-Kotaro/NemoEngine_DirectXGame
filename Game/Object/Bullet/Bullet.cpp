#include "Bullet.h"



void Bullet::Draw() {
	NemoEngine::DrawModel(model_, transform_);
}