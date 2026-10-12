#pragma once
#include <NemoEngine/Tools/Debug/DebugCamera/DebugCamera.h>
#include <NemoEngine/Graphics/Lighting/DirectionalLight/DirectionalLight.h>
#include <NemoEngine/Graphics/Camera/Camera.h>

namespace NemoEngine {

class BaseScene {
public:
    virtual ~BaseScene() = default;

    void SceneInitialize();
    void SceneUpdate();
    void SceneDraw();


protected:
    Camera* GetActiveCamera() { return activeCamera_; };
    void SetActiveCamera(Camera* camera);
    void AxisDraw();

    virtual void Initialize() = 0;
    virtual void Update() = 0;
    virtual void PostUpdate() {};
    virtual void Draw() = 0;

    DirectionalLight directionalLight_;
    Camera defaultCamera_;

#ifdef _DEBUG
    DebugCamera debugCamera_;
#endif // _DEBUG

private:
    Camera* activeCamera_ = nullptr;;
    Camera* followCamera_ = nullptr;;
};

} // namespace NemoEngine