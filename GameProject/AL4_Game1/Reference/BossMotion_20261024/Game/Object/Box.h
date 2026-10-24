#pragma once


#include <NemoEngine/NemoEngine.h>

class Box : public NemoEngine::Object3D {
public:
    void Initialize(const NemoEngine::Vector3& position);
    NemoEngine::Transform& GetBaseTransform() { return baseTransform_; }
    const NemoEngine::Transform& GetBaseTransform() const { return baseTransform_; }
    bool IsParented() const { return isParented_; }
    void SetParented(bool isParented) { isParented_ = isParented; }
    void ApplyVisualTransform(const NemoEngine::Transform& parent, const NemoEngine::Vector3& offset);

protected:
    void OnDraw() override;
private:
    NemoEngine::Transform baseTransform_;
    bool isParented_ = true;
};
