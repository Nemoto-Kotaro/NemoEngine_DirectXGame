#include <NemoEngine/Math/Transform/Transform.h>
#include <NemoEngine/Math/Math3D/Math3D.h>

namespace NemoEngine {

Transform operator*(const Transform& lhs, const Transform& rhs) {
	Transform result;

	// 1. スケールの計算 (親のスケール × 子のスケール)
	result.scale.x = lhs.scale.x * rhs.scale.x;
	result.scale.y = lhs.scale.y * rhs.scale.y;
	result.scale.z = lhs.scale.z * rhs.scale.z;

	// 2. 回転の計算 (親の回転 × 子の回転)
	// ※Quaternionの operator* がすでにこのスタイル（lhs, rhs）で定義されていると仮定しています
	result.rotation = lhs.rotation * rhs.rotation;

	// 3. 位置の計算
	// 子のローカル位置に、親のスケールを適用する
	Vector3 scaledLocalPos = {
		rhs.translate.x * lhs.scale.x,
		rhs.translate.y * lhs.scale.y,
		rhs.translate.z * lhs.scale.z
	};

	// 親の回転を、スケール適用後の子の位置に適用する (Quaternion * Vector3)
	Vector3 rotatedLocalPos = QuaternionMath::RotateVector(lhs.rotation, scaledLocalPos);

	// 親の位置を足し合わせて、最終的なワールド位置にする
	result.translate.x = lhs.translate.x + rotatedLocalPos.x;
	result.translate.y = lhs.translate.y + rotatedLocalPos.y;
	result.translate.z = lhs.translate.z + rotatedLocalPos.z;

	return result;
}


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

} // namespace NemoEngine