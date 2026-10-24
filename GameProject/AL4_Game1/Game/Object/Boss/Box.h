#pragma once


#include <NemoEngine/NemoEngine.h>

class Box : public NemoEngine::Object3D {
public:
    static constexpr float kRadius = 0.5f;
    static float GetScaledRadius(const NemoEngine::Vector3& scale);
    void Initialize(const NemoEngine::Vector3& position);
    NemoEngine::Transform& GetBaseTransform() { return baseTransform_; }
    const NemoEngine::Transform& GetBaseTransform() const { return baseTransform_; }
    NemoEngine::Vector3 GetWorldPosition() const { return GetTransform().translate; }
    bool IsParented() const { return isParented_; }
    void SetParented(bool isParented) { isParented_ = isParented; }
    void DetachFromParent(const NemoEngine::Transform& parent);
    bool AttachToParent(const NemoEngine::Transform& parent);
    void ApplyVisualTransform(const NemoEngine::Transform& parent, const NemoEngine::Vector3& offset);

protected:
    void OnUpdate() override;
    void OnDraw() override;
private:
    NemoEngine::Transform baseTransform_;
    bool isParented_ = true;
};
