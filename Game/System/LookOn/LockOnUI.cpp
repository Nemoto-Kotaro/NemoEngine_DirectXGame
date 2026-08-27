#include "LockOnUI.h"
#include "LockOn.h"

using namespace NemoEngine;

//==================ロックオンレティクル==================

void LockOnReticle::Initialize() {
	sprite_.texture_ = TextureLoad("resources/Textures/Lockon.png");
}


void LockOnReticle::Draw(const LockOn& lockOn, const Camera& camera) {
	//ターゲットに追従して更新
	if (lockOn.ExistTarget()) {
		Vector2 positionScreen = camera.WorldToScreen(lockOn.GetTargetPosition());
		Transform2D targetTransform_ = { .scale{size_},.rotation{0.0f},.position{positionScreen} };
		DrawSprite(sprite_, targetTransform_);
	}

}
