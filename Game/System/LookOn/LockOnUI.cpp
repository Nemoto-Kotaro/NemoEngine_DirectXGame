#include "LockOnUI.h"
#include "LockOn.h"

//==================ロックオンレティクル==================

void LockOnReticle::Initialize() {
	sprite_.texture_ = NemoEngine::TextureLoad("resources/Textures/reticle2D.png");
}


void LockOnReticle::Draw(const LockOn& lockOn, const Camera& camera) {
	//ターゲットに追従して更新
	if (lockOn.ExistTarget()) {
		Vector3 positionScreen = Project(lockOn.GetTargetPosition(), 0.0f, 0.0f, camera.Get2DTargetScreenSize().x, camera.Get2DTargetScreenSize().y, camera.GetViewProjection3DMatrix());
		Transform2D targetTransform_ = { .scale{size_.x,size_.y},.rotation{0.0f},.position{positionScreen.x,positionScreen.y} };
		NemoEngine::DrawSprite(sprite_, targetTransform_);
	}
}