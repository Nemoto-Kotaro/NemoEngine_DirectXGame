#include <NemoEngine/Math/Hierarchy/Hierarchy.h>


namespace NemoEngine {

void Hierarchy::Initialize(Transform* requiredParent, Hierarchy* optionalParentNode) {
	parentTransform = requiredParent;
	parentNode = optionalParentNode;
}

Transform Hierarchy::EvaluateParentTransform() {
	if (parentTransform != nullptr) {
		//親の親（parentNode）がいるなら、さらに上へ遡る
		if (parentNode != nullptr) {
			return parentNode->EvaluateParentTransform() * *parentTransform;
		}

		//親の親はいないが、一番上の親（parentTransform）がいるなら、それをそのまま返す

		return *parentTransform;
	}

	//基本parentTransformが変えるので
	return Transform::Identity();
}

} // namespace NemoEngine