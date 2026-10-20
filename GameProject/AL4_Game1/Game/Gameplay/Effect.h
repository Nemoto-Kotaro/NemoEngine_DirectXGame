#pragma once
#include <NemoEngine/NemoEngine.h>
#include <array>

// 元のヒット・ガード演出と死亡時の8方向散開を、既存のModel描画で再生する。
class Effect {
public:
    enum class Kind { Hit, Guard, Death };
    Effect(NemoEngine::Model model, Kind kind, const NemoEngine::Vector3& position);
    void Update();
    void Draw();
    bool IsFinished() const;
private:
    NemoEngine::Model model_;
    Kind kind_;
    std::array<NemoEngine::Transform, 8> transforms_{};
    float counter_ = 0;
};
