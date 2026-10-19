#pragma once
#include <NemoEngine/Math/Math.h>
#include <cstdint>

namespace NemoEngine {

    struct DirectionalLightData {
        Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
        Vector3 direction = { 0.0f, -1.0f, 0.0f };
        float intensity = 1.0f;
    };

    struct FrameBuffer {
        DirectionalLightData directionalLight;
        float time;
        float padding[3];
    };

    struct MaterialData {
        Vector4 color;
        int32_t enableLighting;
        float padding[3];
        Matrix4x4 uvTransform;
    };

    struct TransformationMatrix {
        Matrix4x4 wvp;
        Matrix4x4 world;
    };

    struct ParticleForGPU {
        Matrix4x4 wvp;
        Matrix4x4 world;
        Vector4 color;
    };

}
