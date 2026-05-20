#include "Camera.h"
#include <cassert>


void Camera::UpdateMatrix() {
	cameraMatrix_ = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
	viewMatrix_ = MatrixMath::Inverse(cameraMatrix_);
	projection2DMatrix_ = MakeOrthographicMatrix(camera2d_.left,camera2d_.top,camera2d_.right,camera2d_.bottom,camera2d_.nearClip,camera2d_.farClip);
	assert(camera3d_.nearClip > 0.0f);
	projection3DMatrix_ = MakePerspectiveFovMatrix(camera3d_.fovY,camera3d_.aspectRatio,camera3d_.nearClip,camera3d_.farClip);
	viewProjection2DMatrix_ = projection2DMatrix_;
	viewProjection3DMatrix_ = MatrixMath::Multiply(viewMatrix_,projection3DMatrix_);
}

