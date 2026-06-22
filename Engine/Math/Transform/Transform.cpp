#include "Transform.h"
#include "Engine/Math/Math3D/Math3D.h"



Matrix4x4 MakeAffineMatrix(const Transform& transform) {
	return  MakeAffineMatrix(transform.scale, transform.rotation, transform.translate);
}


Matrix4x4 Make2DAffineMatrix(const Transform2D& spriteTransform) {
	return  MakeAffineMatrix(
		Vector3(spriteTransform.scale.x, spriteTransform.scale.y, 1.0f),
		Vector3(0.0f, 0.0f, spriteTransform.rotation),
		Vector3(spriteTransform.position.x, spriteTransform.position.y, 0.0f)
	);
}