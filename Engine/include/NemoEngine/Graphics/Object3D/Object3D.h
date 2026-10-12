#pragma once

#include <string>
#include <NemoEngine/Assets/Model/Model.h>
#include <NemoEngine/Math/Transform/Transform.h>

namespace NemoEngine {

// 3D空間での配置と、任意のモデルをまとめた描画用オブジェクト。
// 更新や寿命管理は持たず、GameObjectの継承関係にも依存しない。
class Object3D {
public:
	Model& GetModel() { return model_; }
	const Model& GetModel() const { return model_; }
	Transform& GetTransform() { return transform_; }
	const Transform& GetTransform() const { return transform_; }
	// GetTransform() 経由の変更も反映するため、取得時に再計算する。
	Matrix4x4 GetWorldMatrix() const;

	void SetModel(Model model);
	void LoadModel(const std::string& filePath);
	void ClearVisual();
	bool HasVisual() const { return model_.HasVisual(); }
	void Draw();

private:
	Model model_;
	Transform transform_;
	mutable Matrix4x4 worldMatrix_ = MatrixMath::MakeIdentity4x4();
};

} // namespace NemoEngine
